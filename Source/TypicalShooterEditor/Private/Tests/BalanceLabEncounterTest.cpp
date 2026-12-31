// The encounter of the balance lab (BalanceLab R0a-R0b1): fights small enough to be counted by hand.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceEncounter.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceSetup.h"
#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Shooting/ShootingTags.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TestEnemies.h"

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

	/** 10 damage every half a second, endless rounds. */
	FBalanceSetupStats Rifle()
	{
		FBalanceSetupStats Setup;
		FBalanceWeapon& Weapon = Setup.Weapon.Emplace();
		Weapon.Stats.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
		Weapon.Stats.ShotsPerBurst = 1;
		Weapon.Stats.BurstInterval = 0.5f;
		Weapon.MagazineSize = 100000;
		return Setup;
	}

	/** 40 damage a second after the throw, every 6 s. */
	FBalanceSetupStats Grenade()
	{
		FBalanceSetupStats Setup;
		FGrenadeParams& Params = Setup.Grenade.Emplace();
		Params.Damage = FShotDamage();
		Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 40.f);
		Params.FuseTime = 1.f;
		Params.Cooldown = 6.f;
		return Setup;
	}

	FBalanceSetupStats WithShield(const float Duration, const float Cooldown)
	{
		FShieldParams Params;
		Params.Capacity = 60.f;
		Params.Duration = Duration;
		Params.Cooldown = Cooldown;
		FBalanceSetupStats Setup = Rifle();
		Setup.Shield = FShieldSnapshot::Make(Params, FCharacterStatValues());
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
		Params.GrenadeTargets = 2;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabEncounterGrenadeTest, "TypicalShooter.BalanceLab.Encounter.Grenade", ShootingTest::Flags)
bool FBalanceLabEncounterGrenadeTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabEncounterTest;
	TestEqual(TEXT("One grenade for two"), Run({ Shooters(2, 40.f) }, Grenade()).ClearTime, 1.f, 0.001f);
	TestEqual(TEXT("The third waits for the cooldown"), Run({ Shooters(3, 40.f) }, Grenade()).ClearTime, 7.f, 0.001f);
	TestEqual(TEXT("The cooldown goes on into the next wave"), Run({ Shooters(1, 40.f), Shooters(1, 40.f) }, Grenade()).ClearTime, 7.f, 0.001f);
	FBalanceSetupStats Stronger = Grenade();
	Stronger.Bonuses.Add(ECharacterStat::GrenadeDamage, 100.f);
	TestEqual(TEXT("The setup's bonus counts"), Run({ Shooters(2, 80.f) }, Stronger).ClearTime, 1.f, 0.001f);
	FBalanceEncounterParams Params = Certain();
	Params.bUseGrenade = false;
	TestEqual(TEXT("Switched off"), Run({ Shooters(1, 40.f) }, Grenade(), Params).ClearedShare, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabEncounterShieldTest, "TypicalShooter.BalanceLab.Encounter.Shield", ShootingTest::Flags)
bool FBalanceLabEncounterShieldTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabEncounterTest;
	// 20 shots: dead at 9.5 s after 19 hits.
	TestEqual(TEXT("No shield"), Run({ Shooters(1, 200.f) }, Rifle()).Damage, 190.f, 0.001f);
	TestEqual(TEXT("The shield stops 60"), Run({ Shooters(1, 200.f) }, WithShield(100.f, 1000.f)).Damage, 130.f, 0.001f);
	TestEqual(TEXT("It is still down in the next wave"),
		Run({ Shooters(1, 200.f), Shooters(1, 200.f) }, WithShield(100.f, 1000.f)).Damage, 320.f, 0.001f);
	// Broken by the hit at 2.5 s, ready at 5.5 s: up for the hits at 5.5-8 s, broken again.
	TestEqual(TEXT("Raised again after the cooldown"), Run({ Shooters(1, 200.f) }, WithShield(100.f, 3.f)).Damage, 70.f, 0.001f);
	// Down at 1 s, ready at 2 s, raised with the second wave at 3.5 s: of its hits only those at 4.5 and 5 s pass.
	TestEqual(TEXT("Not wasted on the pause"), Run({ Shooters(1, 20.f), Shooters(1, 70.f) }, WithShield(1.f, 1.f)).Damage, 20.f, 0.001f);
	FBalanceEncounterParams Params = Certain();
	Params.bUseShield = false;
	TestEqual(TEXT("Switched off"), Run({ Shooters(1, 200.f) }, WithShield(100.f, 3.f), Params).Damage, 190.f, 0.001f);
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
	Encounter.Level = 40;
	const FBalanceEncounterResult High = BalanceEncounters::Run(Encounter, Rifle(), Params);
	TestTrue(TEXT("Stronger enemies: longer and costlier"), High.ClearTime > Low.ClearTime && High.Damage > Low.Damage);
	return true;
}

#endif
