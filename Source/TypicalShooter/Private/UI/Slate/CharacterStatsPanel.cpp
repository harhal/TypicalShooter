#include "UI/Slate/CharacterStatsPanel.h"

#include "UI/InventoryUISettings.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SCharacterStatsPanel::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::HitTestInvisible);
	ChildSlot
	[
		SAssignNew(Box, SVerticalBox)
	];
	SetCharacterSheet(FCharacterSheet());
}

void SCharacterStatsPanel::SetCharacterSheet(const FCharacterSheet& Sheet)
{
	Rows = CharacterSheetRows::Build(Sheet);
	Box->ClearChildren();
	Box->AddSlot()
	.AutoHeight()
	[
		SNew(STextBlock)
		.Text(UInventoryUISettings::Get().StatsTitle)
		.Font(HudStyle::Font(EHudFont::Body))
		.ColorAndOpacity(HudStyle::Color(EHudColor::Interactive))
	];
	for (const FCharacterSheetRow& Row : Rows)
	{
		AddRow(Row);
	}
}

void SCharacterStatsPanel::AddRow(const FCharacterSheetRow& Row) const
{
	const FSlateFontInfo Font = HudStyle::Font(EHudFont::Small);
	Box->AddSlot()
	.AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		[
			SNew(STextBlock)
			.Text(Row.Name)
			.Font(Font)
			.ColorAndOpacity(HudStyle::Color(Row.bZero ? EHudColor::TextDim : EHudColor::Text))
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(STextBlock)
			.Text(Row.Value)
			.Font(Font)
			.ColorAndOpacity(HudStyle::Color(Row.bZero ? EHudColor::TextDim : EHudColor::Player))
		]
	];
}
