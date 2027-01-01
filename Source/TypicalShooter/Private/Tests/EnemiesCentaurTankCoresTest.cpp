// Tests of the NeoPlasma cores in the centaur's tanks as authored (NeoPlasma R4b, R12, R13): a tank goes off whole and leaves a pool,
// blasts from outside do not set it off, the beaten boss's body stays and gives up the cores of its whole tanks one by one.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Carry/HandsComponent.h"
#include "Enemies/EnemyTankComponent.h"
#include "InteractionComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/NeoPlasmaTestFixture.h"

namespace EnemiesCentaurTankCoresTest
{
	struct FTankScene
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemyCentaur* Boss = nullptr;
		UEnemyTankComponent* Left = nullptr;
		UEnemyTankComponent* Right = nullptr;

		FTankScene()
		{
			Boss = CentaurTest::Spawn(F, false);
			Left = Boss ? FindObjectFast<UEnemyTankComponent>(Boss, TEXT("TankLeft")) : nullptr;
			Right = Boss ? FindObjectFast<UEnemyTankComponent>(Boss, TEXT("TankRight")) : nullptr;
			F.Tick(0.2f);
		}

		bool IsReady(FAutomationTestBase& Test) const
		{
			return Test.TestTrue(TEXT("The boss with its tanks"), Boss && Left && Right);
		}

		void Empty(UEnemyTankComponent& Tank) const
		{
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Tank.GetHealthLeft() + 1.f);
			IShotDamageReceiver::FindOnActor(Boss)->ReceiveShotDamage(Damage, FHitResult(Boss, &Tank, Tank.GetComponentLocation(), FVector::UpVector));
			F.Tick(0.1f);
		}

		void Beat() const
		{
			Boss->GetHealth()->Lose(Boss->GetHealth()->GetMaxHealth());
			F.Tick(0.2f);
		}

		/** On the floor by Tank, on its side of Boss. */
		FVector GetPlaceBeside(const UEnemyTankComponent& Tank) const
		{
			const FVector Place = Tank.GetComponentLocation() + 90.0 * CentaurTest::SideOf(*Boss, Tank);
			return FVector(Place.X, Place.Y, 100.0);
		}

		void PlaceBeside(ACharacter& Player, const UEnemyTankComponent& Tank) const
		{
			Player.SetActorLocation(GetPlaceBeside(Tank));
			F.Tick(0.3f);
		}

		/** The player as authored, on the floor beside Tank. */
		ACharacter* SpawnPlayerBeside(const UEnemyTankComponent& Tank) const
		{
			UClass* Class = LoadClass<ACharacter>(nullptr, TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C"));
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ACharacter* Player = F.World->SpawnActor<ACharacter>(Class, FTransform(GetPlaceBeside(Tank)), Params);
			Player->SpawnDefaultController();
			F.Tick(0.3f);
			return Player;
		}

		bool IsOffered(const ACharacter& Player) const
		{
			F.Tick(0.2f);
			return Player.FindComponentByClass<UInteractionComponent>()->GetCandidates().Contains(Boss);
		}
	};

	/** Player's hands take a core out of Boss, then it is gone. */
	bool TakeOne(const FTankScene& Scene, const ACharacter& Player)
	{
		UHandsComponent::UseOn(&Player, Scene.Boss);
		ANeoPlasmaCore* Core = Cast<ANeoPlasmaCore>(UHandsComponent::Find(&Player)->GetCarried());
		if (Core)
		{
			Core->Destroy();
		}
		return Core != nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurTankWholeTest, "TypicalShooter.Enemies.Centaur.Tanks.GoOffWhole", ShootingTest::Flags)
bool FEnemiesCentaurTankWholeTest::RunTest(const FString& Parameters)
{
	const EnemiesCentaurTankCoresTest::FTankScene Scene;
	if (!Scene.IsReady(*this))
	{
		return false;
	}
	TestTrue(TEXT("A battery of two in each"), Scene.Left->GetCoresLeft() == 2 && Scene.Right->GetCoresLeft() == 2);
	Scene.Empty(*Scene.Left);
	TestTrue(TEXT("It went off"), Scene.Left->HasExploded());
	TestEqual(TEXT("... with everything in it"), Scene.Left->GetCoresLeft(), 0);
	TestEqual(TEXT("No core fell out"), NeoPlasmaTest::FindAll<ANeoPlasmaCore>(Scene.F).Num(), 0);
	TestTrue(TEXT("The other one is whole"), !Scene.Right->HasExploded() && Scene.Right->GetCoresLeft() == 2);

	const TArray<AEnemyPlasmaPool*> Pools = NeoPlasmaTest::FindAll<AEnemyPlasmaPool>(Scene.F);
	if (!TestEqual(TEXT("One pool on the floor under it"), Pools.Num(), 1))
	{
		return false;
	}
	const AEnemyPlasmaPool* Small = Cast<AEnemyPlasmaPool>(NeoPlasmaTest::LoadCoreClass().GetDefaultObject()->Blast.PoolClass->GetDefaultObject());
	TestTrue(TEXT("Larger than a single core's"), Pools[0]->GetRadius() > Small->GetRadius());
	const float Health = Scene.Boss->GetHealth()->GetHealth();
	Scene.F.Tick(1.5f);
	TestEqual(TEXT("The boss stands in it unhurt"), Scene.Boss->GetHealth()->GetHealth(), Health);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurTankShieldedTest, "TypicalShooter.Enemies.Centaur.Tanks.ShieldedFromBlasts", ShootingTest::Flags)
bool FEnemiesCentaurTankShieldedTest::RunTest(const FString& Parameters)
{
	const EnemiesCentaurTankCoresTest::FTankScene Scene;
	if (!Scene.IsReady(*this))
	{
		return false;
	}
	const float TankFull = Scene.Left->GetHealthLeft();
	const float Health = Scene.Boss->GetHealth()->GetHealth();
	ANeoPlasmaCore* Core = ANeoPlasmaCore::Drop(*Scene.F.World, NeoPlasmaTest::LoadCoreClass(),
		FTransform(Scene.Left->GetComponentLocation() - Scene.Boss->GetActorRightVector() * 100.0), FVector::ZeroVector, 100.f);
	Core->Explode(nullptr);
	Scene.F.Tick(0.1f);
	TestTrue(TEXT("The blast of a core reached the boss"), Scene.Boss->GetHealth()->GetHealth() < Health);
	TestEqual(TEXT("... not what is in the tank"), Scene.Left->GetHealthLeft(), TankFull);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurTankGiveTest, "TypicalShooter.Enemies.Centaur.Tanks.GiveUpTheirCores", ShootingTest::Flags)
bool FEnemiesCentaurTankGiveTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurTankCoresTest;
	const FTankScene Scene;
	if (!Scene.IsReady(*this))
	{
		return false;
	}
	ACharacter* Player = Scene.SpawnPlayerBeside(*Scene.Left);
	TestFalse(TEXT("Nothing to take from the living"), Scene.IsOffered(*Player) || TakeOne(Scene, *Player));
	Scene.Beat();
	Scene.F.Tick(Scene.Boss->DeathLifeSpan); // the containers come off and lie down
	Scene.PlaceBeside(*Player, *Scene.Left);
	TestEqual(TEXT("Beaten, it keeps its cores"), NeoPlasmaTest::FindAll<ANeoPlasmaCore>(Scene.F).Num(), 0);
	TestTrue(TEXT("Offered to who stands by a tank"), Scene.IsOffered(*Player));
	TestFalse(TEXT("... under a name"), IPlayerInteractive::Execute_GetInteractionName(Scene.Boss).IsEmpty());

	UHandsComponent* Hands = UHandsComponent::Find(Player);
	UHandsComponent::UseOn(Player, Scene.Boss);
	const TWeakObjectPtr<AActor> First = Hands->GetCarried();
	if (!TestTrue(TEXT("A core straight into the hands"), First.IsValid() && First->IsA<ANeoPlasmaCore>()))
	{
		return false;
	}
	TestTrue(TEXT("Out of the nearest tank"), Scene.Left->GetCoresLeft() == 1 && Scene.Right->GetCoresLeft() == 2);
	TestTrue(TEXT("Full hands may put it back"), Scene.IsOffered(*Player));
	UHandsComponent::UseOn(Player, Scene.Boss);
	TestTrue(TEXT("... and do"), !Hands->IsFull() && !First.IsValid() && Scene.Left->GetCoresLeft() == 2);

	TestTrue(TEXT("Both, one by one"), TakeOne(Scene, *Player) && TakeOne(Scene, *Player));
	TestEqual(TEXT("The tank is empty"), Scene.Left->GetCoresLeft(), 0);
	Scene.Empty(*Scene.Left);
	TestFalse(TEXT("An empty one does not go off"), Scene.Left->HasExploded());
	TestFalse(TEXT("... and offers nothing"), Scene.IsOffered(*Player));
	Hands->Take(NeoPlasmaTest::Drop(Scene.F, Player->GetActorLocation()));
	TestTrue(TEXT("It takes a core from elsewhere"), Scene.IsOffered(*Player));
	UHandsComponent::UseOn(Player, Scene.Boss);
	TestEqual(TEXT("... and holds it"), Scene.Left->GetCoresLeft(), 1);

	Scene.F.Tick(20.f);
	const ACharacter* Other = Scene.SpawnPlayerBeside(*Scene.Right);
	TestTrue(TEXT("The body stays with the other tank"), IsValid(Scene.Boss) && Scene.IsOffered(*Other));
	TestTrue(TEXT("Both of its cores"), TakeOne(Scene, *Other) && TakeOne(Scene, *Other));
	TestFalse(TEXT("No more"), TakeOne(Scene, *Other));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurTankDeadTest, "TypicalShooter.Enemies.Centaur.Tanks.OfTheBeatenExplode", ShootingTest::Flags)
bool FEnemiesCentaurTankDeadTest::RunTest(const FString& Parameters)
{
	const EnemiesCentaurTankCoresTest::FTankScene Scene;
	if (!Scene.IsReady(*this))
	{
		return false;
	}
	Scene.Beat();
	const ACharacter* Player = Scene.SpawnPlayerBeside(*Scene.Right);
	TestTrue(TEXT("One core is taken out"), EnemiesCentaurTankCoresTest::TakeOne(Scene, *Player));
	const FVector Beside = Scene.Right->GetComponentLocation() + Scene.Boss->GetActorRightVector() * 250.0;
	const USimpleDamageReceiverComponent* Victim = NeoPlasmaTest::SpawnVictim(Scene.F, FVector(Beside.X, Beside.Y, 0.0));

	FHitResult Hit;
	const FVector Side = Scene.Boss->GetActorRightVector() * 400.0;
	const FVector Middle = Scene.Right->GetComponentLocation();
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Player);
	Params.AddIgnoredActor(Victim->GetOwner());
	TestTrue(TEXT("Shots still find the tank"), Scene.F.World->LineTraceSingleByChannel(Hit, Middle + Side, Middle, ECC_GameTraceChannel1, Params)
		&& Hit.GetComponent() == Scene.Right);
	Scene.Empty(*Scene.Right);
	TestTrue(TEXT("It goes off with what is left"), Scene.Right->HasExploded() && Scene.Right->GetCoresLeft() == 0);
	TestTrue(TEXT("... and hurts who stands near"), NeoPlasmaTest::Lost(*Victim) > 0.f);
	TestEqual(TEXT("... and leaves its pool"), NeoPlasmaTest::FindAll<AEnemyPlasmaPool>(Scene.F).Num(), 1);
	TestFalse(TEXT("Nothing is left to take there"), Scene.IsOffered(*Player));
	return true;
}

#endif
