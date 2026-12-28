// Death of the player in the balance lab (BalanceLab R9-R11): the enemy's attack and the player's defence are checked against
// the game's in a bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceDefence.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceEnemyFire.h"
#include "BalanceLab/BalanceSetup.h"
#include "BalanceLab/BalanceSurvival.h"
#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Shield/ShieldComponent.h"
#include "Shooting/IncomingDamage.h"
#include "Shooting/WeaponStats.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/PowerGridTestFixture.h"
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

	FShieldSnapshot Shield(const float Capacity, const float Duration, const float Cooldown)
	{
		FShieldParams Params;
		Params.Capacity = Capacity;
		Params.Duration = Duration;
		Params.Cooldown = Cooldown;
		return FShieldSnapshot::Make(Params, FCharacterStatValues());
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
		const FAttackStats Expected = WeaponStats::Read(*Enemy->GetAbilitySystemComponent(), EAttackSlot::Primary);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabSurvivalDefenceTest, "TypicalShooter.BalanceLab.Survival.Defence", ShootingTest::Flags)
bool FBalanceLabSurvivalDefenceTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabSurvivalTest;
	const ShootingTest::FWorldFixture F(true);
	const PowerGridTest::FArmed Player(F);
	Player.Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Player.Character));
	Player.Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetAttribute(ECharacterStat::Armor), 50.f);
	UShieldComponent* Shield = NewObject<UShieldComponent>(Player.Character);
	Shield->RegisterComponent();
	const UReceiverCooldownsComponent* Cooldowns = Player.Character->FindComponentByClass<UReceiverCooldownsComponent>();

	// Broken by the hits the first time, run out by itself after the long pause.
	const FShieldSnapshot Snapshot = BalanceLabSurvivalTest::Shield(35.f, 2.f, 1.5f);
	FBalanceSetupStats Setup;
	Setup.Shield = Snapshot;
	Setup.Bonuses.Add(ECharacterStat::Armor, 50.f);
	FBalanceDefence Defence(Setup, true);
	FShotDamage Hit;
	Hit.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
	constexpr float Step = 0.01f;
	int32 Hits = 0;
	for (int32 Frame = 0; Frame < 1200; ++Frame)
	{
		if (!Shield->IsUp() && Cooldowns->IsReady(EReceiverSlot::Shield))
		{
			Shield->Raise(Snapshot);
		}
		const bool bPause = Frame > 400 && Frame < 750;
		if (Frame % 40 == 20 && !bPause)
		{
			++Hits;
			TestEqual(*FString::Printf(TEXT("Health lost at %.2f s"), Frame * Step), Defence.TakeHit(Frame * Step, Hit),
				IncomingDamage::Mitigate(Hit, *Player.Asc).GetTotal(), 0.001f);
		}
		F.Tick(Step * 0.5f, Step);
	}
	TestTrue(TEXT("Hits were compared"), Hits > 15);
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

	Setup.Shield = Shield(60.f, 1000.f, 1000.f);
	TestEqual(TEXT("The shield stops 6 hits"), Death().Median.Get(0.f), 7.5f, 0.001f);
	Params.bUseShield = false;
	TestEqual(TEXT("The shield switched off"), Death().Median.Get(0.f), 4.5f, 0.001f);
	Setup.Bonuses.Add(ECharacterStat::Armor, 100.f);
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
