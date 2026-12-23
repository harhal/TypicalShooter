// Shots to kill of the balance lab (BalanceLab R4, R5, R7), checked against real enemies in a bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceKill.h"
#include "BalanceLab/BalanceSetup.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace BalanceLabKillTest
{
	FBalanceWeapon Weapon(const float Damage, const int32 NumProjectiles = 1)
	{
		FBalanceWeapon Result;
		Result.Stats.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage);
		Result.NumProjectiles = NumProjectiles;
		return Result;
	}

	FBalanceEnemy Enemy(const float Health)
	{
		FBalanceEnemy Result;
		Result.Health = Health;
		Result.HeadMultiplier = 2.f;
		return Result;
	}

	FCharacterStatValues Crits(const float Chance)
	{
		FCharacterStatValues Bonuses;
		Bonuses.Add(ECharacterStat::CritChance, Chance);
		return Bonuses;
	}

	AEnemyCharacter* Spawn(const ShootingTest::FWorldFixture& F, UClass* Class, const int32 Level)
	{
		const FTransform Transform(FVector(0.f, 0.f, 100.f));
		AEnemyCharacter* Result = F.World->SpawnActorDeferred<AEnemyCharacter>(Class, Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Result->SetEnemyLevel(Level);
		Result->FinishSpawning(Transform);
		return Result;
	}

	/** Hits of Damage a real enemy takes until its health is gone. */
	int32 CountHits(const AEnemyCharacter* Target, const float Damage)
	{
		int32 Hits = 0;
		while (Target->GetHealth()->GetHealth() > 0.f && Hits < 1000)
		{
			EnemiesTest::Hit(const_cast<AEnemyCharacter*>(Target), Damage);
			++Hits;
		}
		return Hits;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabKillRealEnemiesTest, "TypicalShooter.BalanceLab.Kill.RealEnemies", ShootingTest::Flags)
bool FBalanceLabKillRealEnemiesTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabKillTest;
	const FBalanceWeapon Rifle = Weapon(10.f);
	for (UClass* Class : { ATestEnemy::StaticClass(), ATestEnemyCyberDog::StaticClass(), ATestEnemyImpDrone::StaticClass() })
	{
		for (const int32 Level : { 1, 37 })
		{
			const ShootingTest::FWorldFixture F(true);
			EnemiesTest::SpawnFloor(F);
			const FBalanceEnemy Predicted = BalanceEnemies::Resolve(Class, Level);
			const FString Name = FString::Printf(TEXT("%s level %d"), *Class->GetName(), Level);
			const AEnemyCharacter* Body = Spawn(F, Class, Level);
			const AEnemyCharacter* Head = Spawn(F, Class, Level);
			TestEqual(*(Name + TEXT(": health")), Predicted.Health, Body->GetHealth()->GetMaxHealth(), 0.01f);
			TestEqual(*(Name + TEXT(": head multiplier")), Predicted.HeadMultiplier, Body->GetHeadWeakSpot()->GetMultiplier());

			const TOptional<FBalanceShotsToKill> BodyShots = BalanceKill::GetShots(Rifle, {}, Predicted, FBalanceShotHits::Make(Rifle, 1, 0));
			const TOptional<FBalanceShotsToKill> HeadShots = BalanceKill::GetShots(Rifle, {}, Predicted, FBalanceShotHits::Make(Rifle, 1, 1));
			if (TestTrue(*(Name + TEXT(": the rifle kills it")), BodyShots.IsSet() && HeadShots.IsSet()))
			{
				TestEqual(*(Name + TEXT(": body shots")), BodyShots->WithoutCrits, CountHits(Body, 10.f));
				TestEqual(*(Name + TEXT(": head shots")), HeadShots->WithoutCrits, CountHits(Head, 10.f * Head->GetHeadWeakSpot()->GetMultiplier()));
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabKillPelletsTest, "TypicalShooter.BalanceLab.Kill.Pellets", ShootingTest::Flags)
bool FBalanceLabKillPelletsTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabKillTest;
	const FBalanceWeapon Shotgun = Weapon(6.f, 7);
	auto Shots = [&Shotgun](const int32 Hitting, const int32 Head)
	{
		const TOptional<FBalanceShotsToKill> Result = BalanceKill::GetShots(Shotgun, {}, Enemy(60.f), FBalanceShotHits::Make(Shotgun, Hitting, Head));
		return Result.IsSet() ? Result->WithoutCrits : 0;
	};
	TestEqual(TEXT("All pellets in the body: 42 a shot"), Shots(7, 0), 2);
	TestEqual(TEXT("All pellets in the head: 84 a shot"), Shots(7, 7), 1);
	TestEqual(TEXT("Three hit, one of them the head: 24 a shot"), Shots(3, 1), 3);
	TestEqual(TEXT("More hits than pellets are clamped"), Shots(20, 0), 2);
	TestEqual(TEXT("No hits never kill"), Shots(0, 0), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabKillCritsTest, "TypicalShooter.BalanceLab.Kill.Crits", ShootingTest::Flags)
bool FBalanceLabKillCritsTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabKillTest;
	const FBalanceWeapon Rifle = Weapon(10.f);
	auto Shots = [&Rifle](const float Chance)
	{
		return BalanceKill::GetShots(Rifle, Crits(Chance), Enemy(60.f), FBalanceShotHits::Make(Rifle, 1, 0)).Get(FBalanceShotsToKill());
	};
	const FBalanceShotsToKill Never = Shots(0.f);
	TestEqual(TEXT("No crits: 6 shots"), Never.WithoutCrits, 6);
	TestEqual(TEXT("No crits: the average is the same"), Never.Average, 6.f);
	const FBalanceShotsToKill Always = Shots(100.f);
	TestEqual(TEXT("Always crits (x1.5): 4 shots on average"), Always.Average, 4.f);
	TestEqual(TEXT("... and in the worst case"), Always.Worst10Percent, 4);
	TestEqual(TEXT("... the crit-free number stays"), Always.WithoutCrits, 6);

	// 60 health, 10 or 15 a hit at 50 %: 4 shots need four crits (1/16), 5 need two or more of five (26/32).
	const FBalanceShotsToKill Half = Shots(50.f);
	const float Exact = 4.f / 16.f + 5.f * (26.f / 32.f - 1.f / 16.f) + 6.f * (6.f / 32.f);
	TestEqual(TEXT("Half crits: the exact average"), Half.Average, Exact, 0.05f);
	TestEqual(TEXT("Half crits: the unlucky tenth needs 6"), Half.Worst10Percent, 6);
	TestEqual(TEXT("The same input gives the same answer"), Shots(50.f).Average, Half.Average);
	return true;
}

#endif
