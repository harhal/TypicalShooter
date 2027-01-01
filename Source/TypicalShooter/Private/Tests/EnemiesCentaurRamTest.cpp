// Tests of the centaur's ram as authored (BossCentaur R9-R12): it gallops where the target stood, hurts and throws off who is there and
// stops, brakes when it missed; a wall, a pillar or enough damage to the tanks breaks it into a stun, cover does not stop it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Carry/HandsComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyRamAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyTankComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Push/PushMovement.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/NeoPlasmaTestFixture.h"

namespace EnemiesCentaurRamTest
{
	/** The boss at the origin facing +X, the player in front of it. */
	struct FRamScene
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemyCentaur* Boss = nullptr;
		UEnemyRamAbility* Ram = nullptr;
		ACharacter* Player = nullptr;
		USimpleDamageReceiverComponent* Receiver = nullptr;

		explicit FRamScene(const double Distance = 1200.0)
		{
			Boss = CentaurTest::Spawn(F, false);
			Ram = Boss ? Cast<UEnemyRamAbility>(Boss->GetAbilities()->Find(EnemyTags::Ability_Ram)) : nullptr;
			if (Boss)
			{
				Boss->GetCharacterMovement()->bRunPhysicsWithNoController = true; // nobody leads it here
			}
			Player = CentaurTest::SpawnPlayer(F, FVector(Distance, 0.0, 0.0));
			Receiver = NewObject<USimpleDamageReceiverComponent>(Player);
			Receiver->MaxDurability = 1000.f;
			Receiver->RegisterComponent();
			F.Tick(0.3f);
		}

		bool CanUse() const { return Boss->GetAbilities()->CanUse(EnemyTags::Ability_Ram, Player); }
		bool Use() const { return Boss->GetAbilities()->Use(EnemyTags::Ability_Ram, Player); }
		bool IsRamming() const { return Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Ram); }
		float Lost() const { return Receiver->MaxDurability - Receiver->GetDurability(); }

		/** Frames until the boss is stunned or stops using the ram. */
		void Finish() const
		{
			for (float Time = 0.f; Time < 8.f && IsRamming(); Time += 0.03f)
			{
				F.Tick(0.03f);
			}
		}

		void HitTank(const float Amount) const
		{
			UEnemyTankComponent* Tank = FindObjectFast<UEnemyTankComponent>(Boss, TEXT("TankLeft"));
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
			IShotDamageReceiver::FindOnActor(Boss)->ReceiveShotDamage(Damage, FHitResult(Boss, Tank, Tank->GetComponentLocation(), FVector::UpVector));
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRamHitsTest, "TypicalShooter.Enemies.Centaur.Ram.HitsAndStops", ShootingTest::Flags)
bool FEnemiesCentaurRamHitsTest::RunTest(const FString& Parameters)
{
	const EnemiesCentaurRamTest::FRamScene Scene;
	if (!TestNotNull(TEXT("The boss has a ram"), Scene.Ram))
	{
		return false;
	}
	UHandsComponent* Hands = NewObject<UHandsComponent>(Scene.Player);
	Hands->HoldOffset = FVector(60.0, 0.0, 0.0);
	Hands->RegisterComponent();
	TestTrue(TEXT("The player carries a core"), Hands->Take(NeoPlasmaTest::Drop(Scene.F, Scene.Player->GetActorLocation() + FVector(0.0, 300.0, -90.0))));
	TestTrue(TEXT("Used against a player with a free way"), Scene.Use());
	Scene.F.Tick(Scene.Ram->WindUpTime * 0.8f);
	TestTrue(TEXT("It paws the ground where it stands"), Scene.Boss->GetActorLocation().Size2D() < 10.0);
	Scene.Finish();
	TestTrue(FString::Printf(TEXT("Hurt (%.0f), not killed"), Scene.Lost()), Scene.Lost() > 0.f && Scene.Lost() < 100.f);
	TestEqual(TEXT("Hurt once"), Scene.Lost(), Scene.Ram->RamDamage, 0.01f);
	// The test's player has no client to move it: the throw waits for one.
	const UCharacterMovementComponent* Movement = Scene.Player->GetCharacterMovement();
	double Along = 0.0;
	for (const TSharedPtr<FRootMotionSource>& Source : Movement->CurrentRootMotion.PendingAddRootMotionSources)
	{
		Along += Source->GetScriptStruct() == FRootMotionSource_Push::StaticStruct() ? static_cast<const FRootMotionSource_Push&>(*Source).Velocity.X : 0.0;
	}
	TestTrue(TEXT("Thrown off along the gallop and up"), Along > 0.0 && Movement->PendingLaunchVelocity.Z > 0.0);
	TestFalse(TEXT("The core is knocked out of the hands"), Hands->IsFull());
	TestTrue(TEXT("It stopped there"), Scene.Boss->GetActorLocation().X > 600.0 && Scene.Boss->GetActorLocation().X < 1200.0);
	TestFalse(TEXT("... without a stun"), Scene.Boss->IsStaggered());
	TestEqual(TEXT("The bucket covers it all along"), Scene.Boss->GetBucketPosition(), EEnemyCentaurBucket::Guard);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRamMissesTest, "TypicalShooter.Enemies.Centaur.Ram.MissesAndBrakes", ShootingTest::Flags)
bool FEnemiesCentaurRamMissesTest::RunTest(const FString& Parameters)
{
	const EnemiesCentaurRamTest::FRamScene Scene;
	if (!TestNotNull(TEXT("The boss has a ram"), Scene.Ram))
	{
		return false;
	}
	Scene.Use();
	Scene.F.Tick(Scene.Ram->WindUpTime + 0.1f);
	Scene.Player->SetActorLocation(FVector(1200.0, 500.0, 100.0));
	Scene.Finish();
	TestEqual(TEXT("Who stepped aside is unhurt"), Scene.Lost(), 0.f);
	TestEqual(TEXT("It came to a halt behind where the player stood"), Scene.Boss->GetActorLocation().X, 1200.0 + Scene.Ram->Overrun, 60.0);
	TestTrue(TEXT("It did not follow"), FMath::Abs(Scene.Boss->GetActorLocation().Y) < 30.0);
	TestFalse(TEXT("No stun"), Scene.Boss->IsStaggered());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRamCrashTest, "TypicalShooter.Enemies.Centaur.Ram.PillarOrWallStuns", ShootingTest::Flags)
bool FEnemiesCentaurRamCrashTest::RunTest(const FString& Parameters)
{
	for (const bool bPillar : {false, true})
	{
		const EnemiesCentaurRamTest::FRamScene Scene;
		if (!TestNotNull(TEXT("The boss has a ram"), Scene.Ram))
		{
			return false;
		}
		const FString What = bPillar ? TEXT("Pillar") : TEXT("Wall");
		const FVector At(1500.0, 0.0, 0.0);
		const ALevelCover* Pillar = bPillar ? CentaurTest::SpawnCover(Scene.F, ELevelCoverKind::Pillar, At) : nullptr;
		if (!bPillar)
		{
			EnemiesTest::SpawnFloor(Scene.F, FVector(20.0, 1000.0, 500.0))->SetActorLocation(At);
		}
		TestTrue(What + TEXT(" behind the player: does not hold it back"), Scene.Use());
		Scene.F.Tick(Scene.Ram->WindUpTime + 0.1f);
		Scene.Player->SetActorLocation(FVector(1200.0, 500.0, 100.0));
		Scene.Finish();
		TestTrue(What + TEXT(": stunned"), Scene.Boss->IsStaggered());
		TestEqual(What + TEXT(": the bucket is on the floor"), Scene.Boss->GetBucketPosition(), EEnemyCentaurBucket::Floor);
		TestTrue(What + TEXT(": it stands before it"), Scene.Boss->GetActorLocation().X > 1000.0 && Scene.Boss->GetActorLocation().X < 1450.0);
		TestFalse(What + TEXT(" stands"), Pillar && Pillar->IsBroken());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRamCoverTest, "TypicalShooter.Enemies.Centaur.Ram.SmashesCover", ShootingTest::Flags)
bool FEnemiesCentaurRamCoverTest::RunTest(const FString& Parameters)
{
	const EnemiesCentaurRamTest::FRamScene Scene;
	if (!TestNotNull(TEXT("The boss has a ram"), Scene.Ram))
	{
		return false;
	}
	const ALevelCover* Cover = CentaurTest::SpawnCover(Scene.F, ELevelCoverKind::Full, FVector(800.0, 0.0, 0.0));
	TestFalse(TEXT("Shots do not break it"), Cover->IsDestructible());
	TestTrue(TEXT("Cover in the way does not hold it back"), Scene.Use());
	Scene.Finish();
	TestTrue(TEXT("The cover is broken"), Cover->IsBroken());
	TestTrue(TEXT("It did not save the player"), Scene.Lost() > 0.f);
	TestFalse(TEXT("No stun"), Scene.Boss->IsStaggered());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRamTanksTest, "TypicalShooter.Enemies.Centaur.Ram.TankDamageStuns", ShootingTest::Flags)
bool FEnemiesCentaurRamTanksTest::RunTest(const FString& Parameters)
{
	for (const bool bGalloping : {false, true})
	{
		const EnemiesCentaurRamTest::FRamScene Scene;
		if (!TestNotNull(TEXT("The boss has a ram"), Scene.Ram))
		{
			return false;
		}
		const float Enough = Scene.Ram->TankBreakShare * Scene.Boss->GetHealth()->GetMaxHealth();
		Scene.HitTank(Enough * 2.f);
		Scene.Use();
		Scene.F.Tick(bGalloping ? Scene.Ram->WindUpTime + 0.2f : 0.2f);
		Scene.HitTank(Enough * 0.4f);
		Scene.F.Tick(0.03f);
		TestTrue(TEXT("Little damage, and what came before the ram, do not break it"), Scene.IsRamming());
		Scene.HitTank(Enough * 0.7f);
		Scene.F.Tick(0.03f);
		TestTrue(bGalloping ? TEXT("Stunned in the gallop") : TEXT("Stunned while pawing"), Scene.Boss->IsStaggered() && !Scene.IsRamming());
		const FVector Stood = Scene.Boss->GetActorLocation();
		Scene.F.Tick(0.5f);
		TestTrue(TEXT("It stays where it was"), Scene.Boss->GetActorLocation().Equals(Stood, 5.0));
		TestEqual(TEXT("The player is unhurt"), Scene.Lost(), 0.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRamReachTest, "TypicalShooter.Enemies.Centaur.Ram.NeedsAFreeWay", ShootingTest::Flags)
bool FEnemiesCentaurRamReachTest::RunTest(const FString& Parameters)
{
	const EnemiesCentaurRamTest::FRamScene Scene;
	if (!TestNotNull(TEXT("The boss has a ram"), Scene.Ram))
	{
		return false;
	}
	TestTrue(TEXT("A free way"), Scene.CanUse());
	CentaurTest::SpawnCover(Scene.F, ELevelCoverKind::Pillar, FVector(700.0, 0.0, 0.0));
	TestFalse(TEXT("A pillar before the player"), Scene.CanUse());
	const EnemiesCentaurRamTest::FRamScene Near(300.0);
	TestFalse(TEXT("Too near"), Near.CanUse());
	return true;
}

#endif
