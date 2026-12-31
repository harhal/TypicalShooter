#include "SItemPresetPicker.h"

#include "EditorLook/EditorLook.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "Items/ItemDefinition.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SBoxPanel.h"

void SItemPresetPicker::Construct(const FArguments& InArgs)
{
	const TSharedRef<SVerticalBox> Buttons = SNew(SVerticalBox);
	for (const FItemEditorPreset& Preset : UItemEditorSettings::Get().Presets)
	{
		Buttons->AddSlot()
		.AutoHeight()
		.Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::Tiny))
		[
			SNew(SButton)
			.HAlign(HAlign_Center)
			.Text(Preset.Name)
			.OnClicked_Lambda([OnPicked = InArgs._OnPicked, Item = Preset.Item]
			{
				OnPicked.ExecuteIfBound(Item.LoadSynchronous());
				return FReply::Handled();
			})
		];
	}
	ChildSlot[Buttons];
}
