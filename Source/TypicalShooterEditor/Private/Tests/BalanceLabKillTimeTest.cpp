// Time to kill of the balance lab (BalanceLab R6); its clock is checked against the game's weapon in BalanceLab.ItemWeapon.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceKill.h"
#include "BalanceLab/BalanceSetup.h"
#include "Shooting/ShootingTags.h"
#include "Tests/ShootingTestFixture.h"

namespace BalanceLabKillTimeTest
{
	FBalanceWeapon Rifle(const int32 ShotsToJam, const float JamTime)
	{
		FBalanceWeapon Weapon;
		Weapon.Stats.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
		Weapon.Stats.ShotsPerBurst = 1;
		Weapon.Stats.BurstInterval = 0.5f;
		Weapon.ShotsToJam = ShotsToJam;
		Weapon.JamTime = JamTime;
		return Weapon;
	}

	FBalanceTimeToKill Time(FBalanceWeapon Weapon, const float CritChance = 0.f)
	{
		FBalanceEnemy Enemy;
		Enemy.Health = 60.f;
		Weapon.CritChance = CritChance;
		return BalanceKill::GetTime(Weapon, Enemy, FBalanceShotHits::Make(Weapon, 1, 0)).Get(FBalanceTimeToKill());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabKillTimeJamsTest, "TypicalShooter.BalanceLab.KillTime.Jams", ShootingTest::Flags)
bool FBalanceLabKillTimeJamsTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabKillTimeTest;
	TestEqual(TEXT("6 shots, 0.5 s apart"), Time(Rifle(30, 2.f)).WithoutCrits, 2.5f, 0.001f);
	const FBalanceTimeToKill Jammed = Time(Rifle(4, 2.f));
	TestEqual(TEXT("A jam after the 4th shot: 1.5 + 2 + 0.5"), Jammed.WithoutCrits, 4.f, 0.001f);
	TestEqual(TEXT("Share of the shots to a jam"), Jammed.Jams, 1.5f, 0.001f);
	TestEqual(TEXT("The shot that jams it kills: no wait"), Time(Rifle(6, 2.f)).WithoutCrits, 2.5f, 0.001f);
	TestEqual(TEXT("A weapon that never jams"), Time(Rifle(0, 2.f)).Jams, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabKillTimeCritsTest, "TypicalShooter.BalanceLab.KillTime.Crits", ShootingTest::Flags)
bool FBalanceLabKillTimeCritsTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabKillTimeTest;
	const FBalanceTimeToKill Always = Time(Rifle(30, 2.f), 100.f);
	TestEqual(TEXT("Always crits: 4 shots"), Always.Average, 1.5f, 0.001f);
	TestEqual(TEXT("... without them still 6"), Always.WithoutCrits, 2.5f, 0.001f);
	// 5.125 shots on average (see BalanceLab.Kill.Crits), 0.5 s apart.
	const FBalanceTimeToKill Half = Time(Rifle(30, 2.f), 50.f);
	TestEqual(TEXT("Half crits: average"), Half.Average, 4.125f * 0.5f, 0.03f);
	TestEqual(TEXT("Half crits: the unlucky tenth"), Half.WorstTail, 2.5f, 0.001f);
	return true;
}

#endif
