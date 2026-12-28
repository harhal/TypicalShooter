// Tests of the centaur's slam as authored (BossCentaur R7, R12, R25): seen coming, it hurts who stands in front and smashes cover, then the
// bucket stays down; the wave hurts once, is jumped over and does not pass a pillar.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemySlamAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyShockwave.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"

namespace EnemiesCentaurSlamTest
{
	struct FSlamScene
	{
		AEnemyCentaur* Boss = nullptr;
		UEnemySlamAbility* Slam = nullptr;
		ACharacter* Player = nullptr;
		USimpleDamageReceiverComponent* Receiver = nullptr;

		FSlamScene(const ShootingTest::FWorldFixture& F, const FVector& PlayerAt)
		{
			Boss = CentaurTest::Spawn(F, false);
			Slam = Boss ? Cast<UEnemySlamAbility>(Boss->GetAbilities()->Find(EnemyTags::Ability_Slam)) : nullptr;
			Player = CentaurTest::SpawnPlayer(F, PlayerAt);
			Receiver = NewObject<USimpleDamageReceiverComponent>(Player);
			Receiver->MaxDurability = 1000.f;
			Receiver->RegisterComponent();
			F.Tick(0.3f);
		}

		bool Use() const { return Boss->GetAbilities()->Use(EnemyTags::Ability_Slam, Player); }
		float Lost() const { return Receiver->MaxDurability - Receiver->GetDurability(); }
	};

	const AEnemyShockwave* FindWave(const ShootingTest::FWorldFixture& F)
	{
		const TActorIterator<AEnemyShockwave> It(F.World);
		return It ? *It : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurSlamStepsTest, "TypicalShooter.Enemies.Centaur.Slam.BlowsInARowAndPause", ShootingTest::Flags)
bool FEnemiesCentaurSlamStepsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCentaurSlamTest::FSlamScene Scene(F, FVector(300.0, 0.0, 0.0));
	if (!TestNotNull(TEXT("The boss slams"), Scene.Slam))
	{
		return false;
	}
	TestTrue(TEXT("Used against the player in front"), Scene.Use());
	TestTrue(TEXT("Several blows"), Scene.Slam->Blows > 1);
	const float Blow = Scene.Slam->WindUpTime + Scene.Slam->BlowPause;
	const float JumpTime = 2.f * CentaurTest::GetPlayerDefaults()->GetCharacterMovement()->JumpZVelocity / FMath::Abs(F.World->GetGravityZ());
	TestTrue(TEXT("Who jumped over a wave lands before the next one"), Blow > JumpTime);
	F.Tick(Scene.Slam->WindUpTime * 0.8f);
	for (int32 Index = 0; Index < Scene.Slam->Blows; ++Index)
	{
		const float Before = Scene.Lost();
		TestEqual(TEXT("The bucket is over the head"), Scene.Boss->GetBucketPosition(), EEnemyCentaurBucket::Overhead);
		F.Tick(Scene.Slam->WindUpTime * 0.2f + 0.1f);
		TestEqual(TEXT("It came down"), Scene.Boss->GetBucketPosition(), EEnemyCentaurBucket::Floor);
		const float Taken = Scene.Lost() - Before;
		TestTrue(TEXT("The player is hurt by the bucket"), Taken >= Scene.Slam->StrikeDamage);
		TestTrue(TEXT("... and would live through one blow with full health"), Taken < 100.f);
		TestNotNull(TEXT("The wave runs"), EnemiesCentaurSlamTest::FindWave(F));
		if (Scene.Slam->HasBlowsLeft())
		{
			F.Tick(Blow - Scene.Slam->WindUpTime * 0.2f - 0.1f);
		}
	}
	F.Tick(Scene.Slam->RecoverTime * 0.6f);
	TestEqual(TEXT("The bucket stays down"), Scene.Boss->GetBucketPosition(), EEnemyCentaurBucket::Floor);
	F.Tick(Scene.Slam->RecoverTime * 0.6f);
	TestEqual(TEXT("On guard again"), Scene.Boss->GetBucketPosition(), EEnemyCentaurBucket::Guard);
	TestTrue(TEXT("The slam is over"), !Scene.Slam->IsActive() && Scene.Slam->WasCompleted());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurSlamReachTest, "TypicalShooter.Enemies.Centaur.Slam.OnlyInFront", ShootingTest::Flags)
bool FEnemiesCentaurSlamReachTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCentaurSlamTest::FSlamScene Scene(F, FVector(300.0, 0.0, 0.0));
	if (!TestNotNull(TEXT("The boss slams"), Scene.Slam))
	{
		return false;
	}
	const auto CanReach = [&Scene](const FVector& At)
	{
		Scene.Player->SetActorLocation(At + FVector(0.0, 0.0, 100.0));
		return Scene.Slam->CanReach(*Scene.Boss, Scene.Player);
	};
	TestTrue(TEXT("In front"), CanReach(FVector(300.0, 0.0, 0.0)));
	TestFalse(TEXT("Behind"), CanReach(FVector(-300.0, 0.0, 0.0)));
	TestFalse(TEXT("Far away"), CanReach(FVector(Scene.Slam->Range + 100.0, 0.0, 0.0)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurSlamCoverTest, "TypicalShooter.Enemies.Centaur.Slam.SmashesCover", ShootingTest::Flags)
bool FEnemiesCentaurSlamCoverTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurSlamTest;
	const ShootingTest::FWorldFixture F(true);
	const FSlamScene Scene(F, FVector(330.0, 0.0, 0.0));
	if (!TestNotNull(TEXT("The boss slams"), Scene.Slam))
	{
		return false;
	}
	const ALevelCover* Near = CentaurTest::SpawnCover(F, ELevelCoverKind::Full, FVector(230.0, 0.0, 0.0));
	const ALevelCover* Far = CentaurTest::SpawnCover(F, ELevelCoverKind::Full, FVector(1500.0, 0.0, 0.0));
	Scene.Use();
	F.Tick(Scene.Slam->WindUpTime * 1.1f);
	TestTrue(TEXT("Cover under the bucket is gone"), Near->IsBroken());
	TestTrue(TEXT("It saved nobody"), Scene.Lost() >= Scene.Slam->StrikeDamage);
	F.Tick(Scene.Slam->RecoverTime);
	TestFalse(TEXT("The wave breaks none"), Far->IsBroken());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurSlamWaveTest, "TypicalShooter.Enemies.Centaur.Slam.WaveIsJumpedOver", ShootingTest::Flags)
bool FEnemiesCentaurSlamWaveTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurSlamTest;
	// Out of the bucket's reach, in the wave's way: standing, in the air, behind a pillar.
	for (int32 Case = 0; Case < 3; ++Case)
	{
		const ShootingTest::FWorldFixture F(true);
		const FSlamScene Scene(F, FVector(900.0, 0.0, 0.0));
		if (!TestNotNull(TEXT("The boss slams"), Scene.Slam))
		{
			return false;
		}
		if (Case == 1)
		{
			Scene.Player->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			Scene.Player->SetActorLocation(Scene.Player->GetActorLocation() + FVector(0.0, 0.0, 70.0));
		}
		else if (Case == 2)
		{
			CentaurTest::SpawnCover(F, ELevelCoverKind::Pillar, FVector(700.0, 0.0, 0.0));
		}
		AEnemyShockwave::Launch(Scene.Slam->WaveClass, *Scene.Boss, FVector(200.0, 0.0, 0.0), 0.f);
		F.Tick(2.f);
		const float Damage = Scene.Slam->WaveClass->GetDefaultObject<AEnemyShockwave>()->Damage;
		if (Case == 0)
		{
			TestEqual(TEXT("Standing: hurt once"), Scene.Lost(), Damage, 0.01f);
		}
		else
		{
			TestEqual(Case == 1 ? TEXT("In the air: unhurt") : TEXT("Behind a pillar: unhurt"), Scene.Lost(), 0.f);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurSlamDeadTest, "TypicalShooter.Enemies.Centaur.Slam.WaveGoneWithTheBoss", ShootingTest::Flags)
bool FEnemiesCentaurSlamDeadTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCentaurSlamTest::FSlamScene Scene(F, FVector(300.0, 0.0, 0.0));
	if (!TestNotNull(TEXT("The boss slams"), Scene.Slam) || !TestTrue(TEXT("Used"), Scene.Use()))
	{
		return false;
	}
	F.Tick(Scene.Slam->WindUpTime + 0.1f);
	TestNotNull(TEXT("The wave runs"), EnemiesCentaurSlamTest::FindWave(F));
	EnemiesTest::Hit(Scene.Boss, Scene.Boss->GetHealth()->GetMaxHealth() * 2.f);
	F.Tick(0.1f);
	TestTrue(TEXT("The boss is dead"), Scene.Boss->IsDead());
	TestNull(TEXT("The wave is gone"), EnemiesCentaurSlamTest::FindWave(F));
	return true;
}

#endif
