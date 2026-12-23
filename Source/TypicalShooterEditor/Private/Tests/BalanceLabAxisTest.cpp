// Axes and measures of the balance lab's curves (BalanceLab R0d, R20-R23).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceLabModel.h"
#include "BalanceLab/SBalanceCurveChart.h"
#include "Enemies/EnemyCharacter.h"
#include "Loot/LootItemTemplate.h"
#include "PowerGrid/ReceiverSlots.h"
#include "Tests/ShootingTestFixture.h"

namespace BalanceLabAxisTest
{
	float First(const FBalanceLabModel& Model) { return Model.GetCurrent().Values[0].Get(-1.f); }
	float Last(const FBalanceLabModel& Model) { return Model.GetCurrent().Values.Last().Get(-1.f); }

	FBalanceCurvePoint Point(const float X, const float Damage)
	{
		FBalanceCurvePoint Result;
		Result.X = X;
		Result.Result.Damage = Damage;
		Result.Result.ClearedShare = 1.f;
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabAxisResizeTest, "TypicalShooter.BalanceLab.Curves.ResizeWave", ShootingTest::Flags)
bool FBalanceLabAxisResizeTest::RunTest(const FString& Parameters)
{
	FEnemyWave Wave;
	Wave.Enemies.SetNum(2);
	Wave.Enemies[0].Count = 3;
	Wave.Enemies[1].Count = 1;
	const FEnemyWave Double = BalanceAxes::Resize(Wave, 8);
	TestTrue(TEXT("Twice as many, the same mix"), Double.Enemies[0].Count == 6 && Double.Enemies[1].Count == 2);
	const FEnemyWave One = BalanceAxes::Resize(Wave, 1);
	TestTrue(TEXT("One: of the larger part"), One.Enemies[0].Count == 1 && One.Enemies[1].Count == 0);
	TestEqual(TEXT("An empty wave stays empty"), BalanceAxes::Resize(FEnemyWave(), 5).Enemies.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabAxisEasierLimitTest, "TypicalShooter.BalanceLab.Curves.EasierLimit", ShootingTest::Flags)
bool FBalanceLabAxisEasierLimitTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabAxisTest;
	const TArray<FBalanceCurvePoint> Curve = { Point(0.f, 200.f), Point(10.f, 150.f), Point(20.f, 50.f), Point(30.f, 40.f) };
	const FBalanceLimit Limit = BalanceCurves::FindLimitFromEnd(Curve, 100.f);
	TestEqual(TEXT("Where the damage falls below the health"), Limit.Crossing.Get(-1.f), 15.f, 0.01f);
	TestTrue(TEXT("Lost everywhere"), BalanceCurves::FindLimitFromEnd(Curve, 30.f).bLosesAtStart);
	const FBalanceLimit Won = BalanceCurves::FindLimitFromEnd(Curve, 300.f);
	TestTrue(TEXT("Won everywhere"), !Won.bLosesAtStart && !Won.Crossing.IsSet());

	FBalanceAxisInfo Axis;
	Axis.To = 30.f;
	Axis.Step = 10.f;
	TestEqual(TEXT("A harder axis holds up to the point before"), Axis.GetHeld(15.f), 10.f);
	Axis.bEasier = true;
	TestEqual(TEXT("An easier one needs the point after"), Axis.GetHeld(15.f), 20.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabAxisAxesTest, "TypicalShooter.BalanceLab.Curves.Axes", ShootingTest::Flags)
bool FBalanceLabAxisAxesTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabAxisTest;
	FBalanceLabModel Model;
	Model.SetAxis(EBalanceAxis::EnemyCount);
	TestEqual(TEXT("A point per number of enemies"), Model.GetCurrent().Curve.Num(), BalanceAxes::Get(EBalanceAxis::EnemyCount).GetNumPoints());
	TestTrue(TEXT("More enemies hurt more"), Last(Model) > First(Model));
	Model.SetAxis(EBalanceAxis::Accuracy);
	TestTrue(TEXT("A better aim hurts less"), Last(Model) < First(Model));
	Model.SetAxis(EBalanceAxis::EnemyAccuracy);
	TestTrue(TEXT("A better aim of the enemies hurts more"), Last(Model) > First(Model));
	Model.SetAxis(EBalanceAxis::LootLevel);
	TestEqual(TEXT("The starting items have no loot level"), Last(Model), First(Model));

	FBalancePresetItem Rifle;
	Rifle.Template = LoadObject<ULootItemTemplate>(nullptr, TEXT("/Game/Items/LootTemplates/Common/Common/Common/DA_Loot_RifleReceiver.DA_Loot_RifleReceiver"));
	if (!TestNotNull(TEXT("The rifle template"), Rifle.Template.Get()))
	{
		return false;
	}
	// The starting rifle's cell and its links: a rifle open on every side is certainly fed there.
	Rifle.Location = ReceiverSlots::GetLocation(EReceiverSlot::Weapon);
	for (int32 Rotation = 0; Rotation < 6; ++Rotation)
	{
		Rifle.Rotation = Rotation;
		Model.GetPreset().Items = { Rifle };
		if (BalanceSetup::Resolve(Model.GetPreset().MakeItems(30)).Weapon.IsSet() && BalanceSetup::Resolve(Model.GetPreset().MakeItems(1)).Weapon.IsSet())
		{
			break;
		}
	}
	Model.GetPreset().EnemyLevel = 30;
	Model.Recalculate();
	TestTrue(TEXT("Better loot hurts less"), Last(Model) < First(Model));
	Model.SetAxis(EBalanceAxis::LootLag);
	TestTrue(TEXT("Older loot hurts more"), Last(Model) > First(Model));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabAxisMeasuresTest, "TypicalShooter.BalanceLab.Curves.Measures", ShootingTest::Flags)
bool FBalanceLabAxisMeasuresTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabAxisTest;
	FBalanceLabModel Model;
	Model.SetMeasure(EBalanceMeasure::BodyShotsToKill);
	const float BodyShots = First(Model);
	TestTrue(TEXT("Enemies of a higher level take more shots"), BodyShots >= 1.f && Last(Model) > BodyShots);
	TestFalse(TEXT("There is no limit"), Model.GetCurrent().Limit.Crossing.IsSet());
	Model.SetMeasure(EBalanceMeasure::HeadShotsToKill);
	TestTrue(TEXT("Fewer into the head"), First(Model) < BodyShots);
	Model.SetMeasure(EBalanceMeasure::TimeToKill);
	TestTrue(TEXT("... and more time"), Last(Model) > First(Model));
	Model.SetMeasure(EBalanceMeasure::TimeToDeath);
	Model.SetAxis(EBalanceAxis::EnemyCount);
	TestTrue(TEXT("More enemies kill sooner"), Last(Model) > 0.f && Last(Model) < First(Model));
	Model.SetEnemyAccuracy(0.f);
	TestFalse(TEXT("Who misses never kills"), Model.GetCurrent().Values[0].IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabAxisGridStepTest, "TypicalShooter.BalanceLab.Window.GridStep", ShootingTest::Flags)
bool FBalanceLabAxisGridStepTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Up to 10"), FBalanceChartScale::GetGridStep(10.f), 2.f, 0.001f);
	TestEqual(TEXT("Up to 23"), FBalanceChartScale::GetGridStep(23.f), 5.f, 0.001f);
	TestEqual(TEXT("Up to 0.6"), FBalanceChartScale::GetGridStep(0.6f), 0.1f, 0.001f);
	return true;
}

#endif
