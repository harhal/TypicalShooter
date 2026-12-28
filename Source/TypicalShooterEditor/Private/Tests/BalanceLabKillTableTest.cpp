// The table of every enemy class and the CSV of the balance lab (BalanceLab R8, R25).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceCsv.h"
#include "BalanceLab/BalanceKillTable.h"
#include "BalanceLab/BalanceLabModel.h"
#include "Enemies/EnemyCharacter.h"
#include "BalanceLabGrenadeFixture.h"
#include "Tests/ShootingTestFixture.h"

namespace BalanceLabKillTableTest
{
	TArray<TArray<FString>> Parse(const FString& Csv)
	{
		TArray<FString> Lines;
		Csv.ParseIntoArrayLines(Lines);
		TArray<TArray<FString>> Table;
		for (const FString& Line : Lines)
		{
			Line.ParseIntoArray(Table.AddDefaulted_GetRef(), TEXT(","), false);
		}
		return Table;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabKillTableRowsTest, "TypicalShooter.BalanceLab.Window.KillTable", ShootingTest::Flags)
bool FBalanceLabKillTableRowsTest::RunTest(const FString& Parameters)
{
	FBalanceLabModel Model;
	Model.GetPreset().Items = { BalanceLabTest::GrenadeReceiver() };
	Model.Recalculate();
	const TArray<FBalanceKillRow> Rows = Model.GetKills();
	if (!TestEqual(TEXT("A row per enemy blueprint"), Rows.Num(), BalanceKillTable::FindEnemyClasses().Num())
		|| !TestTrue(TEXT("... all types of the game"), Rows.Num() >= 7))
	{
		return false;
	}
	// The model has loaded them all: their skeleton classes are in memory by now.
	for (const TSubclassOf<AEnemyCharacter>& Class : BalanceKillTable::FindEnemyClasses())
	{
		TestFalse(*FString::Printf(TEXT("%s is not a helper class of the editor"), *Class->GetName()), Class->GetName().StartsWith(TEXT("SKEL_")));
	}
	for (const FBalanceKillRow& Row : Rows)
	{
		TestTrue(*FString::Printf(TEXT("%s dies"), *Row.Enemy.ToString()), Row.Health > 0.f && Row.Body.IsSet() && Row.Head.IsSet() && Row.Grenades.IsSet());
		TestTrue(*FString::Printf(TEXT("%s: the head is no harder"), *Row.Enemy.ToString()), Row.Head && Row.Body && Row.Head->Average <= Row.Body->Average);
	}
	Model.GetPreset().EnemyLevel = 40;
	Model.Recalculate();
	TestTrue(TEXT("Higher enemies take more shots"), Model.GetKills()[0].Body->Average > Rows[0].Body->Average);
	Model.GetPreset().bUseStartingItems = false;
	Model.GetPreset().Items.Reset();
	Model.Recalculate();
	TestFalse(TEXT("Without items there is no grenade"), Model.GetKills()[0].Grenades.IsSet());
	TestTrue(TEXT("... the built-in weapon still kills (ItemUpgrades R2a)"), Model.GetKills()[0].Body.IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabKillTableCsvTest, "TypicalShooter.BalanceLab.Curves.Csv", ShootingTest::Flags)
bool FBalanceLabKillTableCsvTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabKillTableTest;
	FBalanceLabModel Model;
	Model.GetPreset().Note = FText::FromString(TEXT("Say \"hi\""));
	Model.Remember();
	const FString Curves = BalanceCsv::MakeCurves(Model);
	TestTrue(TEXT("Quotes in names are doubled"), Curves.Contains(TEXT("Say \"\"hi\"\"")));
	const TArray<TArray<FString>> Table = Parse(Curves);
	if (!TestEqual(TEXT("A header and a line per point"), Table.Num(), Model.GetCurrent().Curve.Num() + 1))
	{
		return false;
	}
	TestEqual(TEXT("The axis and both setups"), Table[1].Num(), 3);
	TestEqual(TEXT("The numbers of the curve"), FCString::Atof(*Table[1][1]), *Model.GetCurrent().Values[0], 0.01f);

	const TArray<TArray<FString>> Kills = Parse(BalanceCsv::MakeKills(Model.GetKills()));
	TestEqual(TEXT("A header and a line per enemy"), Kills.Num(), Model.GetKills().Num() + 1);
	TestEqual(TEXT("As many cells as headers"), Kills[1].Num(), Kills[0].Num());
	Model.SetEnemyAccuracy(0.f);
	Model.SetMeasure(EBalanceMeasure::TimeToDeath);
	TestTrue(TEXT("No value is an empty cell"), Parse(BalanceCsv::MakeCurves(Model))[1][1].IsEmpty());
	return true;
}

#endif
