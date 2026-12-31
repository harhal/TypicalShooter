// New items of the content browser made from presets (ItemUpgrades R33).

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Abilities/GameplayAbility.h"
#include "Framework/Application/SlateApplication.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemEditor/ItemDefinitionFactory.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "Items/ItemDefinition.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SWindow.h"

namespace ItemEditorPresetsTest
{
	UItemDefinition* Create(const UItemDefinition* Preset)
	{
		UItemDefinitionFactory* Factory = NewObject<UItemDefinitionFactory>();
		Factory->SetPreset(Preset);
		return Cast<UItemDefinition>(Factory->FactoryCreateNew(UItemDefinition::StaticClass(), GetTransientPackage(), NAME_None, RF_NoFlags, nullptr, GWarn));
	}

	FInfo_ItemFragment* FindInfo(UItemDefinition* Item)
	{
		for (TInstancedStruct<FItemFragment>& Fragment : Item->Manifest.Fragments)
		{
			if (FInfo_ItemFragment* Info = Fragment.GetMutablePtr<FInfo_ItemFragment>())
			{
				return Info;
			}
		}
		return nullptr;
	}

	void FindButtons(const TSharedRef<SWidget>& Widget, TArray<TSharedRef<SButton>>& Out)
	{
		if (Widget->GetType() == TEXT("SButton"))
		{
			Out.Add(StaticCastSharedRef<SButton>(Widget));
			return;
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			FindButtons(Children->GetChildAt(Index), Out);
		}
	}

	/** Presses the last preset in the open window, after it was drawn a few times. */
	void PressLast(const int32 Tick, int32& OutButtons)
	{
		const TSharedPtr<SWindow> Window = FSlateApplication::Get().GetActiveModalWindow();
		if (!Window || Tick < 20)
		{
			return;
		}
		TArray<TSharedRef<SButton>> Buttons;
		FindButtons(Window->GetContent(), Buttons);
		OutButtons = Buttons.Num();
		if (Buttons.IsEmpty())
		{
			Window->RequestDestroyWindow();
			return;
		}
		Buttons.Last()->SimulateClick();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEditorPresetWindowTest, "TypicalShooter.ItemEditor.Presets.WindowAsks", ItemBuildFixture::Flags)
bool FItemEditorPresetWindowTest::RunTest(const FString& Parameters)
{
	int32 Tick = 0;
	int32 Buttons = 0;
	const FDelegateHandle Handle = FSlateApplication::Get().OnPreTick().AddLambda([&Tick, &Buttons](float) { ItemEditorPresetsTest::PressLast(++Tick, Buttons); });
	UItemDefinitionFactory* Factory = NewObject<UItemDefinitionFactory>();
	const bool bPicked = Factory->ConfigureProperties();
	FSlateApplication::Get().OnPreTick().Remove(Handle);
	TestEqual(TEXT("A button for every preset"), Buttons, UItemEditorSettings::Get().Presets.Num());
	TestTrue(TEXT("The pressed one is taken"), bPicked);
	const UItemDefinition* Item = Cast<UItemDefinition>(Factory->FactoryCreateNew(UItemDefinition::StaticClass(), GetTransientPackage(), NAME_None, RF_NoFlags, nullptr, GWarn));
	const UItemDefinition* Last = UItemEditorSettings::Get().Presets.Last().Item.LoadSynchronous();
	TestTrue(TEXT("... for the new item"), Item && Last && Item->Manifest.Fragments.Num() == Last->Manifest.Fragments.Num());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEditorPresetsTest, "TypicalShooter.ItemEditor.Presets.MakeANewItem", ItemBuildFixture::Flags)
bool FItemEditorPresetsTest::RunTest(const FString& Parameters)
{
	for (const FItemEditorPreset& Preset : UItemEditorSettings::Get().Presets)
	{
		const FString Name = Preset.Name.ToString();
		const UItemDefinition* Source = Preset.Item.LoadSynchronous();
		UItemDefinition* Item = Source ? ItemEditorPresetsTest::Create(Source) : nullptr;
		FInfo_ItemFragment* Info = Item ? ItemEditorPresetsTest::FindInfo(Item) : nullptr;
		if (!TestNotNull(Name + TEXT(": a new item with a name to fill in"), Info))
		{
			continue;
		}
		TestTrue(Name + TEXT(": not named after the preset"), Info->DisplayName.IsEmpty() && Info->Description.IsEmpty() && !Info->Icon);
		TestFalse(Name + TEXT(": the editor asks for them"), Item->FindProblems().IsEmpty());
		*Info = *Source->Manifest.GetFragmentOfType<FInfo_ItemFragment>();
		TestEqual(Name + TEXT(": nothing else is wrong"), FString::Join(Item->FindProblems(), TEXT("; ")), FString());
		TestEqual(Name + TEXT(": the data of the preset"), Item->Manifest.Fragments.Num(), Source->Manifest.Fragments.Num());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEditorPresetsContentTest, "TypicalShooter.ItemEditor.Presets.OneForEverySlotAndAnUpgrade", ItemBuildFixture::Flags)
bool FItemEditorPresetsContentTest::RunTest(const FString& Parameters)
{
	FGameplayTagContainer Roles;
	bool bUpgrade = false;
	for (const FItemEditorPreset& Preset : UItemEditorSettings::Get().Presets)
	{
		const UItemDefinition* Item = Preset.Item.LoadSynchronous();
		const FItemBuild_ItemFragment* Build = Item ? Item->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		TestTrue(TEXT("Every preset has a name and an item for the slots"), Build && !Preset.Name.IsEmpty());
		if (Build)
		{
			Roles.AppendTags(Build->Roles);
			bUpgrade |= !Build->Ability && !Build->Contributions.IsEmpty();
		}
	}
	const UInventorySlotLayout* Layout = GetDefault<UItemBuildSettings>()->SlotLayout.LoadSynchronous();
	for (const FInventorySlot& Slot : Layout ? Layout->Slots : TArray<FInventorySlot>())
	{
		TestTrue(Slot.Role.ToString() + TEXT(" has a preset"), Roles.HasTagExact(Slot.Role));
	}
	TestTrue(TEXT("So does an upgrade"), bUpgrade);
	return true;
}

#endif
