// The encounter of the balance lab (BalanceLab R0a-R0b1): fights small enough to be counted by hand.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceEncounter.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceSetup.h"
#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Shooting/ShootingTags.h"
#include "Tests/BalanceLabPresetItems.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TestEnemies.h"
#include "Tests/TestLeech.h"

namespace BalanceLabEncounterTest
{
	using FWave = TArray<FBalanceEnemy>;

	/** 10 damage every half a second, the first at once. */
	FBalanceEnemy Shooter(const float Health)
	{
		FBalanceEnemy Enemy;
		Enemy.Health = Health;
		Enemy.Attack.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
		Enemy.Attack.HitTimes = { 0.f };
		Enemy.Attack.Length = 0.5f;
		return Enemy;
	}

	FWave Shooters(const int32 Count, const float Health)
	{
		FWave Wave;
		Wave.Init(Shooter(Health), Count);
		return Wave;
	}

	/** 10 damage every half a second, never jams. */
	FBalanceSetupStats Rifle()
	{
		FBalanceSetupStats Setup;
		FBalanceWeapon& Weapon = Setup.Weapon.Emplace();
		Weapon.Stats.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
		Weapon.Stats.ShotsPerBurst = 1;
		Weapon.Stats.BurstInterval = 0.5f;
		return Setup;
	}

	FBalanceSetupStats WithShield(const float Cooling)
	{
		FBalanceSetupStats Setup = Rifle();
		Setup.Shield = BalanceLabTest::Shield(60.f, Cooling);
		return Setup;
	}

	/** Everything hits, nothing in the head. */
	FBalanceEncounterParams Certain()
	{
		FBalanceEncounterParams Params;
		Params.PlayerAccuracy = 1.f;
		Params.HeadShare = 0.f;
		Params.EnemyAccuracy = 1.f;
		Params.PlayerHealth = 100.f;
		Params.ExplosionTargets = 2;
		Params.MaxTime = 300.f;
		return Params;
	}

	FBalanceEncounterResult Run(const TArray<FWave>& Waves, const FBalanceSetupStats& Setup, const FBalanceEncounterParams& Params = Certain())
	{
		return BalanceEncounters::Run(Waves, 3.f, Setup, Params);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabEncounterWavesTest, "TypicalShooter.BalanceLab.Encounter.Waves", ShootingTest::Flags)
bool FBalanceLabEncounterWavesTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabEncounterTest;
	const FBalanceEncounterResult One = Run({ Shooters(1, 20.f) }, Rifle());
	TestEqual(TEXT("Dead with the second shot"), One.ClearTime, 0.5f, 0.001f);
	TestEqual(TEXT("It hit once"), One.Damage, 10.f, 0.001f);
	TestEqual(TEXT("Always won"), One.WinShare, 1.f);

	const FBalanceEncounterResult Two = Run({ Shooters(1, 20.f), Shooters(1, 20.f) }, Rifle());
	TestEqual(TEXT("The second wave after the pause: 0.5 + 3 + 0.5"), Two.ClearTime, 4.f, 0.001f);
	TestEqual(TEXT("Both waves hit"), Two.Damage, 20.f, 0.001f);

	const FBalanceEncounterResult Five = Run({ Shooters(5, 20.f) }, Rifle());
	const int32 Tokens = GetDefault<UEnemyCoordinationSettings>()->GetTokenCount(5);
	TestEqual(TEXT("Five killed one by one"), Five.ClearTime, 4.5f, 0.001f);
	TestTrue(TEXT("Together they cost more than one by one"), Five.Damage > 5.f * One.Damage);
	TestTrue(TEXT("The fire fades: less than the first moment's fire all the time"), Tokens == 1 || Five.Damage < Tokens * 9 * 10.f);

	FBalanceEncounterParams Params = Certain();
	Params.PlayerHealth = 10.f;
	TestEqual(TEXT("Not enough health: lost"), Run({ Shooters(1, 20.f) }, Rifle(), Params).WinShare, 0.f);
	Params.HeadShare = 1.f;
	Params.PlayerHealth = 100.f;
	FWave Weak = Shooters(1, 20.f);
	Weak[0].HeadMultiplier = 2.f;
	const FBalanceEncounterResult Headshot = Run({ Weak }, Rifle(), Params);
	TestEqual(TEXT("A headshot kills at once"), Headshot.ClearTime, 0.f, 0.001f);
	TestEqual(TEXT("... in every fight"), Headshot.ClearedShare, 1.f);
	TestEqual(TEXT("Nothing to shoot with: never cleared"), Run({ Shooters(1, 20.f) }, FBalanceSetupStats()).ClearedShare, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabEncounterExplosionTest, "TypicalShooter.BalanceLab.Encounter.Explosion", ShootingTest::Flags)
bool FBalanceLabEncounterExplosionTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabEncounterTest;
	FBalanceSetupStats Launcher = Rifle();
	Launcher.Weapon->ExplosionDamage = 10.f;
	const auto ClearTime = [&Launcher](const int32 Enemies, const int32 Targets)
	{
		FBalanceEncounterParams Params = Certain();
		Params.ExplosionTargets = Targets;
		return Run({ Shooters(Enemies, 40.f) }, Launcher, Params).ClearTime;
	};
	TestEqual(TEXT("Only the target: 20 a shot, one after the other"), ClearTime(2, 1), 1.5f, 0.001f);
	TestEqual(TEXT("The neighbour is caught, too"), ClearTime(2, 2), 1.f, 0.001f);
	TestEqual(TEXT("... but no third one"), ClearTime(3, 2), 2.f, 0.001f);
	TestEqual(TEXT("All three are caught"), ClearTime(3, 3), 1.5f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabEncounterShieldTest, "TypicalShooter.BalanceLab.Encounter.Shield", ShootingTest::Flags)
bool FBalanceLabEncounterShieldTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabEncounterTest;
	// 20 shots: dead at 9.5 s after 19 hits.
	const TArray<FWave> Wave = { Shooters(1, 200.f) };
	TestEqual(TEXT("No shield"), Run(Wave, Rifle()).Damage, 190.f, 0.001f);
	TestEqual(TEXT("The shield stops 60"), Run(Wave, WithShield(0.f)).Damage, 130.f, 0.001f);
	TestEqual(TEXT("It is still overheated in the next wave"), Run({ Wave[0], Wave[0] }, WithShield(0.f)).Damage, 320.f, 0.001f);
	TestEqual(TEXT("Cooling as fast as it is hit it stops everything"), Run(Wave, WithShield(20.f)).Damage, 0.f, 0.001f);
	FBalanceSetupStats Fast = Rifle();
	Fast.Shield = BalanceLabTest::Shield(10.f, 5.f);
	TestEqual(TEXT("Cold after 2 s: every fourth hit"), Run(Wave, Fast).Damage, 140.f, 0.001f);
	FBalanceEncounterParams Params = Certain();
	Params.bUseShield = false;
	TestEqual(TEXT("Switched off"), Run(Wave, WithShield(0.f), Params).Damage, 190.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabEncounterEnemyDeathsTest, "TypicalShooter.BalanceLab.Encounter.EnemyDeaths", ShootingTest::Flags)
bool FBalanceLabEncounterEnemyDeathsTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabEncounterTest;
	FBalanceEnemy Kamikaze = Shooter(10000.f);
	Kamikaze.Attack.HitTimes = { 1.2f };
	Kamikaze.Attack.Length = 1.2f;
	Kamikaze.Attack.bOnce = true;
	const FBalanceEncounterResult Blast = Run({ { Kamikaze } }, Rifle());
	TestEqual(TEXT("A kamikaze hits once"), Blast.Damage, 10.f, 0.001f);
	TestEqual(TEXT("... and is gone"), Blast.ClearTime, 1.2f, 0.001f);
	Kamikaze.Attack.CommitTime = 1.2f;
	Kamikaze.Attack.BurnDamage.Amounts.Add(ShootingTags::Damage_Type_Physical, 3.f);
	Kamikaze.Attack.BurnTimes = { 1.5f, 1.8f };
	Kamikaze.Health = 20.f;
	TestEqual(TEXT("Killed before its blast"), Run({ { Kamikaze } }, Rifle()).Damage, 0.f, 0.001f);

	// Dies at 1 s.
	FBalanceEnemy Caster = Shooter(30.f);
	Caster.Attack.HitTimes = { 1.25f, 1.5f };
	Caster.Attack.Length = 10.f;
	Caster.Attack.CommitTime = 1.1f;
	TestEqual(TEXT("Its death calls the mark off"), Run({ { Caster } }, Rifle()).Damage, 0.f, 0.001f);
	Caster.Attack.CommitTime = 0.9f;
	TestEqual(TEXT("A burning mark burns on"), Run({ { Caster } }, Rifle()).Damage, 20.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabEncounterRealEnemiesTest, "TypicalShooter.BalanceLab.Encounter.RealEnemies", ShootingTest::Flags)
bool FBalanceLabEncounterRealEnemiesTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabEncounterTest;
	auto Entry = [](UClass* Class, const int32 Count)
	{
		FEnemyWaveEntry Result;
		Result.EnemyClass = Class;
		Result.Count = Count;
		return Result;
	};
	FBalanceEncounter Encounter;
	Encounter.Waves.AddDefaulted(2);
	Encounter.Waves[0].Enemies = { Entry(ATestEnemy::StaticClass(), 3) };
	Encounter.Waves[1].Enemies = { Entry(ATestEnemy::StaticClass(), 2), Entry(EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::CyberDog), 1) };
	const FBalanceEncounterParams Params;
	const FBalanceEncounterResult Low = BalanceEncounters::Run(Encounter, Rifle(), Params);
	TestEqual(TEXT("Cleared"), Low.ClearedShare, 1.f);
	TestTrue(TEXT("It costs health"), Low.Damage > 0.f);
	TestTrue(TEXT("The unlucky fights cost more"), Low.DamageWorstTail > Low.Damage);
	TestEqual(TEXT("The same input gives the same answer"), BalanceEncounters::Run(Encounter, Rifle(), Params).Damage, Low.Damage);
	Encounter.Waves[0].Enemies.Add(Entry(ATestEnemyLeech::StaticClass(), 2));
	TestEqual(TEXT("Companions of a wave are no opponents"), BalanceEncounters::ResolveWaves(Encounter)[0].Num(), 3);
	Encounter.Waves[0].Enemies.Pop();
	Encounter.Waves[0].Enemies.Add(Entry(EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Scavenger), 1));
	TestEqual(TEXT("A service robot without guards is peaceful"), BalanceEncounters::ResolveWaves(Encounter)[0].Num(), 3);
	Encounter.Waves[0].Enemies.Add(Entry(EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer), 1));
	TestEqual(TEXT("It attacks with a guard"), BalanceEncounters::ResolveWaves(Encounter)[0].Num(), 5);
	Encounter.Waves[0].Enemies.SetNum(1);
	Encounter.Level = 40;
	const FBalanceEncounterResult High = BalanceEncounters::Run(Encounter, Rifle(), Params);
	TestTrue(TEXT("Stronger enemies: longer and costlier"), High.ClearTime > Low.ClearTime && High.Damage > Low.Damage);
	return true;
}

#endif
