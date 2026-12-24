// Power source charges in the balance lab's encounter (BalanceLab R0b1): fights small enough to be counted by hand.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceEncounter.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceSetup.h"
#include "Shooting/ShootingTags.h"
#include "Tests/ShootingTestFixture.h"

namespace BalanceLabChargesTest
{
	/** Count enemies of 10 damage every half a second. */
	TArray<FBalanceEnemy> Shooters(const int32 Count, const float Health)
	{
		FBalanceEnemy Enemy;
		Enemy.Health = Health;
		Enemy.Attack.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
		Enemy.Attack.HitTimes = { 0.f };
		Enemy.Attack.Length = 0.5f;
		TArray<FBalanceEnemy> Enemies;
		Enemies.Init(Enemy, Count);
		return Enemies;
	}

	/** 10 damage every half a second, a reload takes a second. */
	FBalanceSetupStats Rifle(const int32 MagazineSize)
	{
		FBalanceSetupStats Setup;
		FBalanceWeapon& Weapon = Setup.Weapon.Emplace();
		Weapon.Stats.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
		Weapon.Stats.ShotsPerBurst = 1;
		Weapon.Stats.BurstInterval = 0.5f;
		Weapon.MagazineSize = MagazineSize;
		Weapon.ReloadTime = 1.f;
		return Setup;
	}

	void Feed(FBalanceSetupStats& Setup, const EReceiverSlot Slot, const int32 Capacity, const EPowerSourceRefill Refill)
	{
		FPowerSourceParams Source;
		Source.Capacity = Capacity;
		Source.Refill = Refill;
		Source.RefillTime = 2.f;
		Source.HealthCostPercent = 10.f;
		FBalanceSupply::FReceiver& Receiver = Setup.Supply.Receivers.FindOrAdd(Slot);
		Receiver.Sources.Add(Setup.Supply.Sources.Add(Source));
		++Receiver.RequiredPower;
	}

	/** Two rounds, one source with a single charge. */
	FBalanceSetupStats FedRifle(const EPowerSourceRefill Refill)
	{
		FBalanceSetupStats Setup = Rifle(2);
		Feed(Setup, EReceiverSlot::Weapon, 1, Refill);
		return Setup;
	}

	FBalanceEncounterResult Run(const TArray<FBalanceEnemy>& Wave, const FBalanceSetupStats& Setup, const float EnemyAccuracy = 0.f)
	{
		FBalanceEncounterParams Params;
		Params.PlayerAccuracy = 1.f;
		Params.HeadShare = 0.f;
		Params.EnemyAccuracy = EnemyAccuracy;
		Params.GrenadeTargets = 1;
		Params.PlayerHealth = 100.f;
		Params.MaxTime = 300.f;
		return BalanceEncounters::Run(MakeArrayView(&Wave, 1), 3.f, Setup, Params);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabEncounterReloadChargesTest, "TypicalShooter.BalanceLab.Encounter.ReloadCharges", ShootingTest::Flags)
bool FBalanceLabEncounterReloadChargesTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabChargesTest;
	// Shots at 0 and 0.5, the paid reload, shots at 1.5 and 2.
	const FBalanceSetupStats Single = FedRifle(EPowerSourceRefill::None);
	TestEqual(TEXT("The source pays one reload"), Run(Shooters(1, 40.f), Single).ClearTime, 2.f, 0.001f);
	TestEqual(TEXT("... and no second one"), Run(Shooters(1, 50.f), Single).ClearedShare, 0.f);

	// Empty at 0.5, full again at 2.5: that reload ends at 3.5.
	FBalanceSetupStats Battery = FedRifle(EPowerSourceRefill::Battery);
	Battery.Supply.NumBatteries = 1;
	TestEqual(TEXT("The reload waits for the refill"), Run(Shooters(1, 50.f), Battery).ClearTime, 3.5f, 0.001f);
	TestEqual(TEXT("One battery, one refill"), Run(Shooters(1, 70.f), Battery).ClearedShare, 0.f);
	FBalanceSetupStats Soul = FedRifle(EPowerSourceRefill::Soul);
	Soul.Supply.NumBatteries = 1;
	TestEqual(TEXT("A battery is no soul"), Run(Shooters(1, 50.f), Soul).ClearedShare, 0.f);
	Soul.Supply.NumSouls = 1;
	TestEqual(TEXT("A soul refills"), Run(Shooters(1, 50.f), Soul).ClearTime, 3.5f, 0.001f);

	// Both sources are needed: the endless one alone is too weak.
	FBalanceSetupStats Two = FedRifle(EPowerSourceRefill::None);
	Feed(Two, EReceiverSlot::Weapon, 0, EPowerSourceRefill::None);
	TestEqual(TEXT("Too little power left"), Run(Shooters(1, 50.f), Two).ClearedShare, 0.f);
	Two.Supply.Receivers[EReceiverSlot::Weapon].RequiredPower = 1;
	TestEqual(TEXT("Enough power left"), Run(Shooters(1, 50.f), Two).ClearTime, 3.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabEncounterPainTest, "TypicalShooter.BalanceLab.Encounter.PainConverter", ShootingTest::Flags)
bool FBalanceLabEncounterPainTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabChargesTest;
	// Refills at 0.5 and 2.5; the last shot empties the magazine: its reload in the pause (4.5) empties the source again.
	const FBalanceEncounterResult Paid = Run(Shooters(1, 60.f), FedRifle(EPowerSourceRefill::Pain));
	TestEqual(TEXT("Cleared with the second refill"), Paid.ClearTime, 4.f, 0.001f);
	TestEqual(TEXT("Every refill takes 10 % of the health"), Paid.HealthPaid, 30.f, 0.001f);
	TestEqual(TEXT("It counts as damage of the fight"), Paid.Damage, 30.f, 0.001f);

	FBalanceSetupStats Greedy = FedRifle(EPowerSourceRefill::Pain);
	Greedy.Supply.Sources[0].HealthCostPercent = 60.f;
	const FBalanceEncounterResult Waiting = Run(Shooters(1, 100.f), Greedy);
	TestEqual(TEXT("It never kills: the second refill waits"), Waiting.HealthPaid, 60.f, 0.001f);
	TestEqual(TEXT("... and the fight is stuck"), Waiting.ClearedShare, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabEncounterAbilityChargesTest, "TypicalShooter.BalanceLab.Encounter.AbilityCharges", ShootingTest::Flags)
bool FBalanceLabEncounterAbilityChargesTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabChargesTest;
	FBalanceSetupStats Grenade;
	FGrenadeParams& Params = Grenade.Grenade.Emplace();
	Params.Damage = FShotDamage();
	Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 40.f);
	Params.FuseTime = 1.f;
	Params.Cooldown = 6.f;
	Feed(Grenade, EReceiverSlot::Grenade, 1, EPowerSourceRefill::None);
	TestEqual(TEXT("The stored grenade and a paid one"), Run(Shooters(2, 40.f), Grenade).ClearTime, 7.f, 0.001f);
	TestEqual(TEXT("... are all"), Run(Shooters(3, 40.f), Grenade).ClearedShare, 0.f);

	// 30 shots, dead at 14.5 s after 29 hits; the shield stops 6 of them each time: from 0, from 5.5 and from 11 s.
	FShieldParams ShieldParams;
	ShieldParams.Capacity = 60.f;
	ShieldParams.Duration = 100.f;
	ShieldParams.Cooldown = 3.f;
	FBalanceSetupStats Shield = Rifle(100000);
	Shield.Shield = FShieldSnapshot::Make(ShieldParams, FCharacterStatValues());
	TestEqual(TEXT("A shield without a price"), Run(Shooters(1, 300.f), Shield, 1.f).Damage, 110.f, 0.001f);
	Feed(Shield, EReceiverSlot::Shield, 1, EPowerSourceRefill::None);
	TestEqual(TEXT("The stored raise and a paid one"), Run(Shooters(1, 300.f), Shield, 1.f).Damage, 170.f, 0.001f);
	return true;
}

#endif
