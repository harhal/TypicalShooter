// Death of the player in the balance lab (BalanceLab R9-R11): the enemy's attack is checked against the game's in a bare world, the
// player's defence in BalanceLab.ItemShield.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceEnemyFire.h"
#include "BalanceLab/BalanceSetup.h"
#include "BalanceLab/BalanceSurvival.h"
#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/AttackAttributeSet.h"
#include "Tests/BalanceLabPresetItems.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace BalanceLabSurvivalTest
{
	/** Fires 10 damage every half a second. */
	FBalanceEnemy Shooter(const int32 Level = 1)
	{
		FBalanceEnemy Enemy;
		Enemy.Level = Level;
		Enemy.Attack.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
		Enemy.Attack.HitTimes = { 0.f };
		Enemy.Attack.Length = 0.5f;
		return Enemy;
	}

	/** Shots before Seconds. */
	int32 CountShots(const FBalanceEnemy& Enemy, const int32 Count, const float Seconds)
	{
		TArray<FBalanceEnemy> Group;
		Group.Init(Enemy, Count);
		FBalanceEnemyFire Fire(Group);
		int32 Shots = 0;
		while (Fire.Step(Seconds).IsSet())
		{
			++Shots;
		}
		return Shots;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabSurvivalEnemyAttackTest, "TypicalShooter.BalanceLab.Survival.EnemyAttack", ShootingTest::Flags)
bool FBalanceLabSurvivalEnemyAttackTest::RunTest(const FString& Parameters)
{
	for (const int32 Level : { 1, 37 })
	{
		const ShootingTest::FWorldFixture F(true);
		EnemiesTest::SpawnFloor(F);
		const FTransform Transform(FVector(0.f, 0.f, 100.f));
		AEnemyCharacter* Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(ATestEnemy::StaticClass(), Transform);
		Enemy->SetEnemyLevel(Level);
		Enemy->FinishSpawning(Transform);
		const FAttackStats Expected = UAttackAttributeSet::ReadStats(*Enemy->GetAbilitySystemComponent(), EAttackSlot::Primary);
		const FBalanceEnemy Predicted = BalanceEnemies::Resolve(ATestEnemy::StaticClass(), Level);
		const FString Name = FString::Printf(TEXT("Level %d: "), Level);
		TestTrue(*(Name + TEXT("the enemy deals damage")), Expected.Damage.GetTotal() > 0.f);
		TestEqual(*(Name + TEXT("level")), Predicted.Level, Level);
		TestEqual(*(Name + TEXT("damage")), Predicted.Attack.Damage.GetTotal(), Expected.Damage.GetTotal(), 0.001f);
		const int32 NumProjectiles = Enemy->AttackAbility.GetDefaultObject()->Pattern.GetNumProjectiles();
		const float BurstLength = (Expected.ShotsPerBurst - 1) * Expected.ShotInterval;
		if (TestEqual(*(Name + TEXT("projectiles of a burst")), Predicted.Attack.HitTimes.Num(), Expected.ShotsPerBurst * NumProjectiles))
		{
			TestEqual(*(Name + TEXT("time of the last shot")), Predicted.Attack.HitTimes.Last(), BurstLength, 0.0001f);
		}
		TestEqual(*(Name + TEXT("time to the next burst")), Predicted.Attack.Length, BurstLength + Expected.BurstInterval, 0.0001f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabSurvivalTokensTest, "TypicalShooter.BalanceLab.Survival.Tokens", ShootingTest::Flags)
bool FBalanceLabSurvivalTokensTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabSurvivalTest;
	const float Seconds = 12.f;
	const int32 Alone = CountShots(Shooter(), 1, Seconds);
	TestEqual(TEXT("One enemy fires all the time"), Alone, 24);
	for (const int32 Level : { 1, 60 })
	{
		for (const int32 Count : { 2, 5, 9 })
		{
			const int32 Tokens = GetDefault<UEnemyCoordinationSettings>()->GetTokenCount(Count, GetDefault<UEnemyLevelSettings>()->GetTokenBonus(Level));
			TestEqual(*FString::Printf(TEXT("%d enemies of level %d: as many fire as there are tokens"), Count, Level),
				CountShots(Shooter(Level), Count, Seconds), Alone * FMath::Min(Tokens, Count));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabSurvivalDeathTest, "TypicalShooter.BalanceLab.Survival.Death", ShootingTest::Flags)
bool FBalanceLabSurvivalDeathTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabSurvivalTest;
	FBalanceSurvivalParams Params;
	Params.PlayerHealth = 100.f;
	Params.MaxTime = 120.f;
	Params.EnemyAccuracy = 1.f;
	FBalanceSetupStats Setup;
	auto Death = [&] { return BalanceSurvival::GetPlayerDeath(Shooter(), 1, Setup, Params); };

	const FBalanceSurvival Certain = Death();
	TestEqual(TEXT("10 hits of 10, the first at once"), Certain.Median.Get(0.f), 4.5f, 0.001f);
	TestEqual(TEXT("Nothing is random: the best case is the same"), Certain.BestTail.Get(0.f), 4.5f, 0.001f);
	TestEqual(TEXT("... and the worst"), Certain.WorstTail.Get(0.f), 4.5f, 0.001f);

	Setup.Shield = BalanceLabTest::Shield(60.f);
	TestEqual(TEXT("The shield stops 6 hits"), Death().Median.Get(0.f), 7.5f, 0.001f);
	Params.bUseShield = false;
	TestEqual(TEXT("The shield switched off"), Death().Median.Get(0.f), 4.5f, 0.001f);
	Setup.Armor = 100.f;
	TestEqual(TEXT("100 armor halves the damage: 20 hits"), Death().Median.Get(0.f), 9.5f, 0.001f);
	Setup = FBalanceSetupStats();

	Params.EnemyAccuracy = 0.5f;
	const FBalanceSurvival Half = Death();
	TestEqual(TEXT("Half the shots hit: about 20 shots"), Half.Median.Get(0.f), 9.5f, 0.75f);
	TestTrue(TEXT("The luck spreads the time"), Half.WorstTail.Get(0.f) < Half.Median.Get(0.f) && Half.Median.Get(0.f) < Half.BestTail.Get(0.f));
	TestEqual(TEXT("The same input gives the same answer"), Death().BestTail.Get(0.f), Half.BestTail.Get(0.f));

	Params.EnemyAccuracy = 0.f;
	TestFalse(TEXT("Nobody hits: the player lives"), Death().Median.IsSet());
	return true;
}

#endif
