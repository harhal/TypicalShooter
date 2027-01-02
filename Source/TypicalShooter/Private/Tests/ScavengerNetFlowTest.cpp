// The scavenger on the client of a listen server (ServiceRobots R23): what the client sees of its anger, grip, grinding, tank and docking, and
// that the client's own character is really held.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/ServiceRobots/ServiceRobotAlertComponent.h"
#include "Enemies/Types/EnemyScavenger.h"
#include "Recycling/RecyclingStation.h"
#include "Recycling/ServiceRobotComponent.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/MovementNetFixture.h"
#include "Tests/ShootingTestFixture.h"

namespace ScavengerNetFlowTest
{
	/** A flat part of the sandbox. */
	const FVector Place(-1300.0, -200.0, 0.0);

	struct FSeen
	{
		TWeakObjectPtr<AEnemyScavenger> Robot;
		bool bAngry = false;
		bool bHeld = false;
		double Dragged = 0.0;
		FVector GrippedAt = FVector::ZeroVector;
		bool bBone = false;
		bool bWalksAgain = false;
		bool bCalm = false;
		bool bPile = false;
		bool bGrinds = false;
		int32 MostCells = 0;
		bool bEnters = false;
		bool bInside = false;
		bool bGone = false;
	};

	int32 CountFilledCells(const AEnemyScavenger& Robot)
	{
		int32 Filled = 0;
		for (const UStaticMeshComponent* Part : TInlineComponentArray<UStaticMeshComponent*>(&Robot))
		{
			Filled += Part->GetName().StartsWith(TEXT("TankCell")) && Part->GetStaticMesh() ? 1 : 0;
		}
		return Filled;
	}

	/** Server: the client's player in front of an angry scavenger, a pile of scrap and a station aside. */
	void SetUp(FAutomationTestBase& Test, const MovementNetTest::FState& State, FSeen& Seen)
	{
		UWorld& World = *State.Server->GetWorld();
		UClass* Robots = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Scavenger);
		UClass* Stations = LoadClass<ARecyclingStation>(nullptr, TEXT("/Game/Recycling/Blueprints/Common/Common/Common/BP_RecyclingStation_Scrap.BP_RecyclingStation_Scrap_C"));
		if (!Test.TestNotNull(TEXT("BP_Enemy_Scavenger"), Robots) || !Test.TestNotNull(TEXT("BP_RecyclingStation_Scrap"), Stations))
		{
			return;
		}
		State.Server->TeleportTo(Place + FVector(0.0, -400.0, 100.0), FRotator(0.0, 90.0, 0.0));
		World.SpawnActor<ARecyclingStation>(Stations, Place + FVector(0.0, 600.0, 0.0), FRotator(0.0, -90.0, 0.0));
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Seen.Robot = World.SpawnActor<AEnemyScavenger>(Robots, Place + FVector(0.0, 0.0, 60.0), FRotator(0.0, -90.0, 0.0), Params);
		Seen.Robot->GetAlert()->Provoke(*State.Server);
	}

	/** Scrap lies on the level's static geometry only; the sandbox's own floor is a dynamic body, the arenas' floors are static. */
	bool LeavePile(UWorld& World, const FVector& At)
	{
		AActor* Floor = World.SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Floor);
		Box->SetBoxExtent(FVector(100.0, 100.0, 10.0));
		Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Box->SetCollisionObjectType(ECC_WorldStatic);
		Box->SetCollisionResponseToAllChannels(ECR_Ignore);
		Box->SetCanEverAffectNavigation(false);
		Floor->SetRootComponent(Box);
		Box->RegisterComponent();
		Floor->SetActorLocation(At - FVector(0.0, 0.0, 10.0));
		return World.GetSubsystem<UScrapPileSubsystem>()->Leave(1.f, At + FVector(0.0, 0.0, 50.0), 0.0);
	}

	void Watch(const MovementNetTest::FState& State, FSeen& Seen)
	{
		if (!Seen.Robot.IsValid())
		{
			Seen.bGone = Seen.bInside && !TActorIterator<AEnemyScavenger>(State.Client->GetWorld());
			return;
		}
		TActorIterator<AEnemyScavenger> It(State.Client->GetWorld());
		if (!It)
		{
			return;
		}
		const AEnemyScavenger& Robot = **It;
		const EEnemyMeleeState Melee = Robot.GetMeleeState();
		const float Speed = State.Client->GetCharacterMovement()->MaxWalkSpeed;
		const bool bAttacking = Robot.GetAlert()->IsAttacking();
		Seen.bAngry |= bAttacking;
		if (Melee == EEnemyMeleeState::Grind)
		{
			Seen.GrippedAt = Seen.bHeld ? Seen.GrippedAt : State.Client->GetActorLocation();
			Seen.bHeld |= Speed == 0.f;
			State.Client->AddMovementInput(-FVector::YAxisVector); // the player tries to walk away
			Seen.Dragged = FMath::Max(Seen.Dragged, FVector::Dist2D(State.Client->GetActorLocation(), Seen.GrippedAt));
		}
		const int32 Cells = CountFilledCells(Robot);
		Seen.bBone |= Seen.bHeld && Cells == 1;
		Seen.bWalksAgain |= Seen.bBone && Speed > 0.f;
		if (Seen.bBone && !Seen.bCalm && !bAttacking)
		{
			Seen.bCalm = true;
			Seen.bPile = LeavePile(*Seen.Robot->GetWorld(), Place + FVector(150.0, 100.0, 0.0));
		}
		Seen.bGrinds |= Melee == EEnemyMeleeState::Shred;
		Seen.MostCells = FMath::Max(Seen.MostCells, Cells);
		const EDockPhase Phase = Robot.GetService()->GetDockPhase();
		Seen.bEnters |= Phase == EDockPhase::Entering;
		Seen.bInside |= Phase == EDockPhase::Inside;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerNetFlowTest, "TypicalShooter.ServiceRobots.Scavenger.Net.ClientSeesItsWork", ShootingTest::Flags)
bool FScavengerNetFlowTest::RunTest(const FString& Parameters)
{
	using namespace ScavengerNetFlowTest;
	const TSharedRef<MovementNetTest::FState> State = MakeShared<MovementNetTest::FState>();
	const TSharedRef<FSeen> Seen = MakeShared<FSeen>();
	MovementNetTest::Start(*this, State, [this, State, Seen] { SetUp(*this, *State, *Seen); });
	const TSharedRef<double> Started = MakeShared<double>(0.0);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State, Seen, Started]()
	{
		*Started = *Started == 0.0 ? FPlatformTime::Seconds() : *Started;
		if (State->IsReady())
		{
			Watch(*State, *Seen);
		}
		return !State->IsReady() || Seen->bGone || FPlatformTime::Seconds() - *Started > 60.0;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Seen]()
	{
		TestTrue(TEXT("The client sees that it attacks"), Seen->bAngry);
		TestTrue(TEXT("The client's player is held"), Seen->bHeld);
		TestTrue(*FString::Printf(TEXT("... and cannot walk away (%.0f cm)"), Seen->Dragged), Seen->Dragged < 20.0);
		TestTrue(TEXT("A bone is seen in the tank"), Seen->bBone);
		TestTrue(TEXT("The player walks again"), Seen->bWalksAgain);
		TestTrue(TEXT("It calms down"), Seen->bCalm);
		TestTrue(TEXT("A pile lies there"), Seen->bPile);
		TestTrue(TEXT("It grinds the pile"), Seen->bGrinds);
		TestTrue(TEXT("The scrap is seen beside the bone"), Seen->MostCells >= 2);
		TestTrue(TEXT("It goes into the station"), Seen->bEnters && Seen->bInside);
		TestTrue(TEXT("It is gone there too"), Seen->bGone);
		return true;
	}));
	MovementNetTest::Finish(State);
	return true;
}

#endif
