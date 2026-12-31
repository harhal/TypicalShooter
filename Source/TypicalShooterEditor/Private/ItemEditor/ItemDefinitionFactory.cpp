#include "ItemEditor/ItemDefinitionFactory.h"

#include "Editor.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "Items/ItemDefinition.h"
#include "SItemPresetPicker.h"
#include "Widgets/SWindow.h"

UItemDefinitionFactory::UItemDefinitionFactory()
{
	SupportedClass = UItemDefinition::StaticClass();
	bCreateNew = true;
	bEditAfterNew = true;
}

bool UItemDefinitionFactory::ConfigureProperties()
{
	Preset = nullptr;
	const TSharedRef<SWindow> Window = SNew(SWindow)
		.Title(UItemEditorSettings::GetText(EItemEditorText::PresetTitle))
		.SizingRule(ESizingRule::Autosized)
		.SupportsMaximize(false)
		.SupportsMinimize(false);
	Window->SetContent(SNew(SItemPresetPicker).OnPicked_Lambda([this, WeakWindow = TWeakPtr<SWindow>(Window)](const UItemDefinition* Picked)
	{
		SetPreset(Picked);
		if (const TSharedPtr<SWindow> Shown = WeakWindow.Pin())
		{
			Shown->RequestDestroyWindow();
		}
	}));
	GEditor->EditorAddModalWindow(Window);
	return Preset != nullptr; // closed without a choice = no new asset
}

UObject* UItemDefinitionFactory::FactoryCreateNew(UClass* Class, UObject* Parent, const FName Name, const EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	UItemDefinition* Item = NewObject<UItemDefinition>(Parent, Class, Name, Flags | RF_Transactional);
	if (Preset)
	{
		Item->Manifest = Preset->Manifest;
	}
	for (TInstancedStruct<FItemFragment>& Fragment : Item->Manifest.Fragments)
	{
		if (Fragment.GetPtr<FInfo_ItemFragment>())
		{
			Fragment = TInstancedStruct<FItemFragment>::Make<FInfo_ItemFragment>();
		}
	}
	return Item;
}

FString UItemDefinitionFactory::GetDefaultNewAssetName() const
{
	return UItemEditorSettings::Get().NewAssetName;
}
