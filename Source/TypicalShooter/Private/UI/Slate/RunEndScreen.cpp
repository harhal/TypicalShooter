#include "UI/Slate/RunEndScreen.h"

#include "GameLoop/GameLoopSettings.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "UI/Style/HudStyle.h"

FText RunEndTexts::Title(const ERunOutcome Outcome)
{
	return GetDefault<UGameLoopSettings>()->RunEndTitles.FindRef(Outcome);
}

FText RunEndTexts::Subtitle(const ERunOutcome Outcome)
{
	return GetDefault<UGameLoopSettings>()->RunEndLines.FindRef(Outcome);
}

void SRunEndScreen::Construct(const FArguments& InArgs)
{
	Outcome = InArgs._Outcome;
	const EHudColor TitleColor = Outcome == ERunOutcome::Won ? EHudColor::Player : EHudColor::Danger;
	FLinearColor Veil = HudStyle::Color(EHudColor::Panel);
	Veil.A = HudStyle::Get().VeilOpacity;
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(HudStyle::WhiteBrush())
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
				.ShadowOffset(FVector2D(HudStyle::Get().TitleShadow))
				.Text(GetTitle())
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, HudStyle::Space(EHudSpace::Section), 0.f, 0.f)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(EHudFont::Body))
				.ColorAndOpacity(HudStyle::Color(EHudColor::TextDim))
				.Text(GetSubtitle())
			]
		]
	];
}
