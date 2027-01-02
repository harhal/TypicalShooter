// A full scavenger in an arena of a built level (ServiceRobots R15), Play In Editor on Lvl_Rooms with the real navmesh: while a fight
// keeps the doors shut it does not hang at them, afterwards it goes to a station in the corridor and into it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Editor.h"
#include "EngineUtils.h"
#include "NavigationData.h"
#include "NavigationSystem.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/Types/EnemyScavenger.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Recycling/CargoComponent.h"
#include "Recycling/RecyclingStation.h"
#include "Recycling/RecyclingTags.h"
#include "Recycling/ServiceRobotComponent.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "Tests/PlayerMortalityTestGuard.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestMaps.h"

namespace ServiceRobotsShutArenaFlowTest
{
	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ALevelArena> Arena;
		TWeakObjectPtr<AEnemyScavenger> Robot;
		double Since = 0.0;

		ARecyclingStation* FindStation(const TFunctionRef<bool(const ARecyclingStation&)> Fits) const
		{
			for (TActorIterator<ARecyclingStation> It(World.Get()); It; ++It)
			{
				if (Fits(**It))
				{
					return *It;
				}
			}
			return nullptr;
		}

		/** The arena nearest to a station, with doors a fight shuts. */
		bool Find()
		{
			World = PIETestWorld::FindAuthority();
			if (!World.IsValid())
			{
				return false;
			}
			const ARecyclingStation* Station = FindStation([](const ARecyclingStation&) { return true; });
			double Nearest = TNumericLimits<double>::Max();
			for (TActorIterator<ALevelArena> It(World.Get()); Station && It; ++It)
			{
				const double Dist = It->SpawnPoints.IsEmpty() || It->Doors.IsEmpty() ? Nearest : FVector::Dist(It->SpawnPoints[0].GetLocation(), Station->GetActorLocation());
				if (Dist < Nearest)
				{
					Nearest = Dist;
					Arena = *It;
				}
			}
			UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World.Get());
			return Arena.IsValid() && Nav && !Nav->IsNavigationBuildInProgress();
		}

		void LockDoors(const bool bLocked) const
		{
			for (ALevelDoor* Door : Arena->Doors)
			{
				Door->SetArenaLocked(bLocked);
			}
		}

		void AddRobot()
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			const FTransform At(Arena->SpawnPoints[0].GetLocation() + FVector(0.0, 0.0, 100.0));
			Robot = World->SpawnActor<AEnemyScavenger>(EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Scavenger), At, Params);
			if (!Robot->GetController())
			{
				Robot->SpawnDefaultController();
			}
			Robot->GetCargo()->Add(RecyclingTags::Cargo_Scrap, Robot->GetCargo()->Capacity);
			Since = World->GetTimeSeconds();
		}

		bool InState(const TCHAR* Name) const
		{
			const AEnemyAIController* Controller = Robot.IsValid() ? Cast<AEnemyAIController>(Robot->GetController()) : nullptr;
			return Controller && Controller->GetActiveStateNames().Contains(FName(Name));
		}

		/** It does not cut a hole into the navmesh under itself. */
		bool IsOnNavmesh() const
		{
			FNavLocation At;
			const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World.Get());
			return Nav->ProjectPointToNavigation(Robot->GetNavAgentLocation(), At, FVector(50.0, 50.0, 50.0), Nav->GetNavDataForProps(Robot->GetNavAgentPropertiesRef(), Robot->GetActorLocation()));
		}

		double GetTime() const { return World.IsValid() ? World->GetTimeSeconds() - Since : 0.0; }
	};

	void Until(FAutomationTestBase* Test, const TSharedRef<FState>& State, const FString& What, const double Timeout, TFunction<bool()> Condition)
	{
		const TSharedRef<double> Started = MakeShared<double>(0.0);
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, State, What, Timeout, Started, Condition = MoveTemp(Condition)]
		{
			if (Test->HasAnyErrors() || Condition())
			{
				return true;
			}
			*Started = *Started == 0.0 ? FPlatformTime::Seconds() : *Started;
			if (FPlatformTime::Seconds() - *Started < Timeout)
			{
				return false;
			}
			const AEnemyScavenger* Robot = State->Robot.Get();
			Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s; it is at %s"), Timeout, *What, Robot ? *Robot->GetActorLocation().ToCompactString() : TEXT("-")));
			return true;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FServiceRobotsShutArenaTest, "TypicalShooter.ServiceRobots.Scavenger.Station.AfterFight", ShootingTest::Flags)
bool FServiceRobotsShutArenaTest::RunTest(const FString& Parameters)
{
	using namespace ServiceRobotsShutArenaFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	EnemyWavesTestGuard::DisableEnemyWaves();
	PlayerMortalityTestGuard::KeepPlayersImmortal();
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TestMaps::Rooms));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([]
	{
		for (TActorIterator<ALevelRoomsBuilder> It(GEditor->GetEditorWorldContext().World()); It; ++It)
		{
			It->Seed = 19181; // always the same level
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	Until(this, State, TEXT("An arena with a station by it"), 60.0, [State] { return State->Find(); });
	Until(this, State, TEXT("A full scavenger behind shut doors waits there"), 40.0, [this, State]
	{
		if (!State->Robot.IsValid())
		{
			State->LockDoors(true);
			State->AddRobot();
		}
		TestTrue(TEXT("It gets into no station"), State->Robot->GetService()->GetDockPhase() == EDockPhase::None);
		return State->GetTime() > 12.0 && State->InState(TEXT("Wander")) && State->IsOnNavmesh();
	});
	Until(this, State, TEXT("The fight is over: it finds the way and goes in"), 90.0, [State]
	{
		State->LockDoors(false);
		return State->FindStation([](const ARecyclingStation& Station) { return !Station.IsFree(); }) != nullptr;
	});
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	PlayerMortalityTestGuard::RestoreMortality();
	return true;
}

#endif
