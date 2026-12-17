#include "UI/Slate/InventoryKeyHintsLine.h"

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
		AddText(FText::Format(INVTEXT("[{0}]"), Hint.Key), EHudColor::Interactive, FMargin(14.f, 0.f, 6.f, 0.f));
		AddText(Hint.Label, EHudColor::Text, FMargin(0.f, 0.f, 14.f, 0.f));
	}
}
