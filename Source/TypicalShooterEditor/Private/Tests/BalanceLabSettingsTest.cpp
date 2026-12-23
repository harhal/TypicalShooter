// The balance lab's settings pages: every axis, measure and text of the window is filled in.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceLabLookSettings.h"
#include "BalanceLab/BalanceLabSettings.h"
#include "Enemies/EnemyCharacter.h"
#include "Loot/LootTable.h"
#include "Tests/ShootingTestFixture.h"
#include "TypicalShooterCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabSettingsTest, "TypicalShooter.BalanceLab.Window.Settings", ShootingTest::Flags)
bool FBalanceLabSettingsTest::RunTest(const FString& Parameters)
{
	const UEnum* Texts = StaticEnum<EBalanceText>();
	for (int32 Index = 0; Index < Texts->NumEnums() - 1; ++Index)
	{
		TestFalse(*FString::Printf(TEXT("Text %s is empty"), *Texts->GetNameStringByIndex(Index)),
			BalanceText::Get(static_cast<EBalanceText>(Texts->GetValueByIndex(Index))).IsEmpty());
	}
	for (int32 Index = 0; Index < static_cast<int32>(EBalanceAxis::Num); ++Index)
	{
		const FBalanceAxisInfo Axis = BalanceAxes::Get(static_cast<EBalanceAxis>(Index));
		TestTrue(*FString::Printf(TEXT("Axis %d has a name, a length and a step"), Index), !Axis.Name.IsEmpty() && Axis.To > Axis.From && Axis.Step > 0.f && Axis.Tick > 0.f);
	}
	for (int32 Index = 0; Index < static_cast<int32>(EBalanceMeasure::Num); ++Index)
	{
		TestFalse(*FString::Printf(TEXT("Measure %d has no name"), Index), BalanceAxes::GetName(static_cast<EBalanceMeasure>(Index)).IsEmpty());
	}
	const UBalanceLabSettings& Settings = UBalanceLabSettings::Get();
	TestTrue(TEXT("The first fight has a player, an enemy and loot"), Settings.Character.LoadSynchronous() && Settings.Enemy.LoadSynchronous() && Settings.LootTable.LoadSynchronous());
	TestTrue(TEXT("There are colours for the setups"), UBalanceLabLookSettings::Get().SetupColors.Num() > 1);
	return true;
}

#endif
