#include "UI/Slate/SurrenderDialog.h"

#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "SurrenderDialog"

FText SurrenderTexts::Title()
{
	return LOCTEXT("Title", "LEAVE THE SHIFT?");
}

FText SurrenderTexts::Warning()
{
	return LOCTEXT("Warning", "ALL LOOT FOUND WILL BE LOST");
}

FText SurrenderTexts::Hints()
{
	return LOCTEXT("Hints", "A / Enter - leave      B / Right mouse - stay");
}

void SSurrenderDialog::Construct(const FArguments& InArgs)
{
	FrameBrush = HudStyle::FrameBrush(EHudColor::Danger);
	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SNew(SBorder)
		.BorderImage(&FrameBrush)
		.Padding(HudStyle::FramePadding() * 3.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(EHudFont::Heading))
				.ColorAndOpacity(HudStyle::Color(EHudColor::Text))
				.Text(SurrenderTexts::Title())
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(EHudFont::Body))
				.ColorAndOpacity(HudStyle::Color(EHudColor::Danger))
				.Text(SurrenderTexts::Warning())
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(EHudFont::Small))
				.ColorAndOpacity(HudStyle::Color(EHudColor::Interactive))
				.Text(SurrenderTexts::Hints())
			]
		]
	];
}

#undef LOCTEXT_NAMESPACE
