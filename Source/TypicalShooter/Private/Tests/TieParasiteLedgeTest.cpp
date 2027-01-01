// A tie parasite where the navmesh does not reach (TieParasite R1): a push throws it to the very edge of a ledge or into a corner, and the
// paths from there fail. PIE on Lvl_TestSandbox: it steps back onto the navmesh and runs on.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "Enemies/Types/EnemyTieParasite.h"
#include "NavigationSystem.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/PIETestWorld.h"
#include "Tests/PlayerMortalityTestGuard.h"
#include "Tests/TestMaps.h"

namespace TieParasiteLedgeTest
{
	struct FState
	{
		TWeakObjectPtr<AEnemyTieParasite> Parasite;
		FVector Start = FVector::ZeroVector;
		double Since = 0.0;
	};

	bool IsOnNavmesh(const UNavigationSystemV1& Nav, const FVector& Feet, const FVector& Extent = INVALID_NAVEXTENT)
	{
		FNavLocation Found;
		return Nav.ProjectPointToNavigation(Feet, Found, Extent);
	}

	/** A flat floor beside the navmesh: no path starts there, yet the mesh is a step away. */
	bool FindEdge(const APawn& Player, FVector& Edge)
	{
		const UWorld* World = Player.GetWorld();
		const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		if (!Nav || !IsOnNavmesh(*Nav, Player.GetNavAgentLocation()))
		{
			return false; // not built yet
		}
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(&Player);
		for (double X = -2000.0; X <= 2000.0; X += 10.0)
		{
			for (double Y = -2000.0; Y <= 2000.0; Y += 10.0)
			{
				const FVector Over = Player.GetActorLocation() + FVector(X, Y, 400.0);
				FHitResult Floor;
				if (!World->LineTraceSingleByChannel(Floor, Over, Over - FVector(0.0, 0.0, 800.0), ECC_Visibility, Params) || Floor.ImpactNormal.Z < 0.99)
				{
					continue;
				}
				const FVector Centre = Floor.ImpactPoint + FVector(0.0, 0.0, 40.0);
				const bool bFree = !World->OverlapBlockingTestByChannel(Centre, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(35.f), Params);
				if (bFree && !IsOnNavmesh(*Nav, Floor.ImpactPoint) && IsOnNavmesh(*Nav, Floor.ImpactPoint, FVector(90.0, 90.0, 100.0)))
				{
					Edge = Centre;
					return true;
				}
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteLedgeTest, "TypicalShooter.TieParasite.Flow.LeavesALedge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FTieParasiteLedgeTest::RunTest(const FString& Parameters)
{
	using namespace TieParasiteLedgeTest;
	PlayerMortalityTestGuard::KeepPlayersImmortal();
	AEnemyWaveSpawner::SetWavesEnabled(false);
	TestMaps::StartPIE(TestMaps::Sandbox);
	const TSharedRef<FState> State = MakeShared<FState>();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		UWorld* World = PIETestWorld::FindAuthority();
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		State->Since = State->Since == 0.0 ? FPlatformTime::Seconds() : State->Since;
		const bool bLate = FPlatformTime::Seconds() - State->Since > 30.0;
		if (!Player || !Player->GetPawn() || !FindEdge(*Player->GetPawn(), State->Start))
		{
			return bLate && !TestTrue(TEXT("The map has an edge the navmesh does not reach"), false);
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		State->Parasite = World->SpawnActor<AEnemyTieParasite>(EnemyTypesTestContent::LoadTypeClass(TEXT("TieParasite")), State->Start, FRotator::ZeroRotator, Params);
		State->Since = 0.0;
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->Since = State->Since == 0.0 ? FPlatformTime::Seconds() : State->Since;
		const bool bLeft = State->Parasite.IsValid() && FVector::Dist2D(State->Parasite->GetActorLocation(), State->Start) > 300.0;
		if (!bLeft && FPlatformTime::Seconds() - State->Since <= 15.0)
		{
			return false;
		}
		TestTrue(FString::Printf(TEXT("Runs on from the edge at %s"), *State->Start.ToString()), bLeft);
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([]()
	{
		AEnemyWaveSpawner::SetWavesEnabled(true);
		return true;
	}));
	PlayerMortalityTestGuard::RestoreMortality();
	return true;
}

#endif
