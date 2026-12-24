#include "UI/Slate/InventoryKeyHintsLine.h"

#include "UI/InventoryUISettings.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SInventoryKeyHintsLine::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::HitTestInvisible);
	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SAssignNew(Line, SHorizontalBox)
	];
}

void SInventoryKeyHintsLine::SetHints(const TArray<FInventoryKeyHint>& InHints)
{
	Hints = InHints;
	Line->ClearChildren();
	auto AddText = [this](const FText& Text, const EHudColor Color, const FMargin& Padding)
	{
		Line->AddSlot()
		.AutoWidth()
		.Padding(Padding)
		[
			SNew(STextBlock)
			.Text(Text)
			.Font(HudStyle::Font(EHudFont::Body))
			.ColorAndOpacity(HudStyle::Color(Color))
		];
	};
	for (const FInventoryKeyHint& Hint : Hints)
	{
		AddText(FText::Format(UInventoryUISettings::Get().KeyCapFormat, Hint.Key), EHudColor::Interactive, FMargin(HudStyle::Space(EHudSpace::Hint), 0.f, HudStyle::Space(EHudSpace::Group), 0.f));
		AddText(Hint.Label, EHudColor::Text, FMargin(0.f, 0.f, HudStyle::Space(EHudSpace::Hint), 0.f));
	}
}
