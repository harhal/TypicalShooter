// The settings page of the item editor: every text and tab is filled in.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemEditor/ItemEditorSettings.h"
#include "Tests/ShootingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEditorSettingsTest, "TypicalShooter.ItemEditor.Settings", ShootingTest::Flags)
bool FItemEditorSettingsTest::RunTest(const FString& Parameters)
{
	const UEnum* Texts = StaticEnum<EItemEditorText>();
	for (int32 Index = 0; Index < Texts->NumEnums() - 1; ++Index)
	{
		TestFalse(FString::Printf(TEXT("Text %s is empty"), *Texts->GetNameStringByIndex(Index)),
			UItemEditorSettings::GetText(static_cast<EItemEditorText>(Texts->GetValueByIndex(Index))).IsEmpty());
	}
	const UEnum* Tabs = StaticEnum<EItemEditorTab>();
	for (int32 Index = 0; Index < Tabs->NumEnums() - 1; ++Index)
	{
		TestFalse(FString::Printf(TEXT("Tab %s has no title"), *Tabs->GetNameStringByIndex(Index)),
			UItemEditorSettings::Get().Tabs.FindRef(static_cast<EItemEditorTab>(Tabs->GetValueByIndex(Index))).IsEmpty());
	}
	return true;
}

#endif
