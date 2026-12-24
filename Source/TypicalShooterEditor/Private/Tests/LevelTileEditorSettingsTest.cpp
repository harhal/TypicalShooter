// The settings page of the level tile windows: every window, tab, column and text is filled in, the shared icons exist.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EditorLook/EditorLook.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "Styling/AppStyle.h"
#include "Tests/ShootingTestFixture.h"

namespace LevelTileEditorSettingsTestPrivate
{
	/** Calls Check with every value of T. */
	template <typename T>
	void ForEach(TFunctionRef<void(T, const FString&)> Check)
	{
		const UEnum* Enum = StaticEnum<T>();
		for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index)
		{
			Check(static_cast<T>(Enum->GetValueByIndex(Index)), Enum->GetNameStringByIndex(Index));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorSettingsTest, "TypicalShooter.LevelTileEditor.Settings", ShootingTest::Flags)
bool FLevelTileEditorSettingsTest::RunTest(const FString& Parameters)
{
	using namespace LevelTileEditorSettingsTestPrivate;
	const ULevelTileEditorSettings& Settings = ULevelTileEditorSettings::Get();
	ForEach<ELevelTileEditorText>([this](const ELevelTileEditorText Text, const FString& Name)
	{
		TestFalse(*FString::Printf(TEXT("Text %s is empty"), *Name), LevelTileEditorText::Get(Text).IsEmpty());
	});
	ForEach<ELevelTileEditorTab>([this, &Settings](const ELevelTileEditorTab Tab, const FString& Name)
	{
		TestFalse(*FString::Printf(TEXT("Tab %s has no title"), *Name), Settings.Tabs.FindRef(Tab).IsEmpty());
	});
	ForEach<ELevelTileEditorColumn>([this, &Settings](const ELevelTileEditorColumn Column, const FString& Name)
	{
		TestTrue(*FString::Printf(TEXT("Column %s has a width"), *Name), Settings.Columns.FindRef(Column).Width > 0.f);
	});
	TSet<FName> Layouts;
	ForEach<ELevelTileEditorWindow>([this, &Layouts](const ELevelTileEditorWindow Window, const FString& Name)
	{
		const FLevelTileEditorWindow& Look = LevelTileEditorWindows::Get(Window);
		TestTrue(*FString::Printf(TEXT("Window %s has an id, a title and a layout"), *Name), !Look.Toolkit.IsNone() && !Look.Title.IsEmpty() && !Look.Layout.IsNone());
		TestFalse(*FString::Printf(TEXT("Window %s shares its layout name"), *Name), Layouts.Contains(Look.Layout));
		Layouts.Add(Look.Layout);
	});
	ForEach<EEditorIcon>([this](const EEditorIcon Icon, const FString& Name)
	{
		TestTrue(*FString::Printf(TEXT("Icon %s is a brush of the editor"), *Name), EditorLook::GetBrush(Icon) != FAppStyle::Get().GetDefaultBrush());
	});
	return true;
}

#endif
