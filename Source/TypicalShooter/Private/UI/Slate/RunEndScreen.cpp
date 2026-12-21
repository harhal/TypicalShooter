#include "UI/Slate/RunEndScreen.h"

#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "UI/Style/HudStyle.h"

#define LOCTEXT_NAMESPACE "RunEndScreen"

FText RunEndTexts::Title(const ERunOutcome Outcome)
{
	switch (Outcome)
	{
	case ERunOutcome::Won: return LOCTEXT("Won", "CONTRACT TERMS AMENDED");
	case ERunOutcome::Lost: return LOCTEXT("Lost", "OVERTIME CLAUSE IN EFFECT");
	default: return FText::GetEmpty();
	}
}

FText RunEndTexts::Subtitle(const ERunOutcome Outcome)
{
	switch (Outcome)
	{
	case ERunOutcome::Won: return LOCTEXT("WonLine", "The finale is won. Returning to the lobby...");
	case ERunOutcome::Lost: return LOCTEXT("LostLine", "Every employee is down. Returning to the lobby...");
	default: return FText::GetEmpty();
	}
}

void SRunEndScreen::Construct(const FArguments& InArgs)
{
	Outcome = InArgs._Outcome;
	const EHudColor TitleColor = Outcome == ERunOutcome::Won ? EHudColor::Player : EHudColor::Danger;
	FLinearColor Veil = HudStyle::Color(EHudColor::Panel);
	Veil.A = 0.85f;
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(Veil)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(EHudFont::Counter))
				.ColorAndOpacity(HudStyle::Color(TitleColor))
				.ShadowOffset(FVector2D(2.f, 2.f))
				.Text(GetTitle())
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 12.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(EHudFont::Body))
				.ColorAndOpacity(HudStyle::Color(EHudColor::TextDim))
				.Text(GetSubtitle())
			]
		]
	];
}

#undef LOCTEXT_NAMESPACE
