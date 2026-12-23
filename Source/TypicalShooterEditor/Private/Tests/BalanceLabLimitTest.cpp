// The curve of a fight's damage and its crossing with the player's health (BalanceLab R0c).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceCurve.h"
#include "BalanceLab/BalanceSetup.h"
#include "Enemies/EnemyCharacter.h"
#include "Shooting/ShootingTags.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestEnemies.h"

namespace BalanceLabLimitTest
{
	/** Points at 1, 2, 3...; a negative damage = never cleared. */
	TArray<FBalanceCurvePoint> Curve(const TArray<float>& Damages)
	{
		TArray<FBalanceCurvePoint> Points;
		for (const float Damage : Damages)
		{
			FBalanceCurvePoint& Point = Points.AddDefaulted_GetRef();
			Point.X = Points.Num();
			Point.Result.Damage = FMath::Max(Damage, 0.f);
			Point.Result.ClearedShare = Damage < 0.f ? 0.f : 1.f;
		}
		return Points;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabEncounterLimitTest, "TypicalShooter.BalanceLab.Encounter.Limit", ShootingTest::Flags)
bool FBalanceLabEncounterLimitTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabLimitTest;
	const FBalanceLimit Middle = BalanceCurves::FindLimit(Curve({ 40.f, 80.f, 120.f, 60.f, 200.f }), 100.f);
	TestFalse(TEXT("It holds at the start"), Middle.bLosesAtStart);
	TestEqual(TEXT("The first crossing, between the points"), Middle.Crossing.Get(0.f), 2.5f, 0.001f);
	const FBalanceLimit Start = BalanceCurves::FindLimit(Curve({ 100.f, 200.f }), 100.f);
	TestTrue(TEXT("Lost at the start"), Start.bLosesAtStart && !Start.Crossing.IsSet());
	const FBalanceLimit Never = BalanceCurves::FindLimit(Curve({ 10.f, 20.f }), 100.f);
	TestTrue(TEXT("Holds to the end"), !Never.bLosesAtStart && !Never.Crossing.IsSet());
	TestEqual(TEXT("A fight never cleared is lost, whatever its damage"), BalanceCurves::FindLimit(Curve({ 10.f, 20.f, -1.f }), 100.f).Crossing.Get(0.f), 3.f, 0.001f);

	TArray<float> Xs;
	const TArray<FBalanceCurvePoint> Swept = BalanceCurves::Sweep(1.f, 10.f, 4.f, [&Xs](const float X)
	{
		Xs.Add(X);
		return FBalanceEncounterResult();
	});
	TestTrue(TEXT("Every step and the end"), Xs == TArray<float>({ 1.f, 5.f, 9.f, 10.f }));
	TestEqual(TEXT("A point per fight"), Swept.Num(), 4);

	FBalanceEncounter Encounter;
	FEnemyWaveEntry& Entry = Encounter.Waves.AddDefaulted_GetRef().Enemies.AddDefaulted_GetRef();
	Entry.EnemyClass = ATestEnemy::StaticClass();
	Entry.Count = 3;
	FBalanceSetupStats Setup;
	FBalanceWeapon& Weapon = Setup.Weapon.Emplace();
	Weapon.Stats.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 15.f);
	Weapon.Stats.BurstInterval = 0.2f;
	Weapon.MagazineSize = 30;
	Weapon.ReloadTime = 1.f;
	const FBalanceEncounterParams Params;
	const TArray<FBalanceCurvePoint> Levels = BalanceCurves::SweepEnemyLevel(Encounter, Setup, Params, 1, 100, 33);
	if (TestEqual(TEXT("Levels 1, 34, 67, 100"), Levels.Num(), 4))
	{
		TestTrue(TEXT("The same setup pays more on a higher level"), Levels.Last().Result.Damage > Levels[0].Result.Damage);
		Encounter.Level = 34;
		TestEqual(TEXT("A point is the fight of its level"), Levels[1].Result.Damage, BalanceEncounters::Run(Encounter, Setup, Params).Damage);
	}
	return true;
}

#endif
