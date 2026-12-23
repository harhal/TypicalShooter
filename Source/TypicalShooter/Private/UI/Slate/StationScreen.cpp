#include "UI/Slate/StationScreen.h"

#include "GameLoop/GameLoopSettings.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

FText StationScreenTexts::ComingSoon()
{
	return GetDefault<UGameLoopSettings>()->StationSoonText;
}

FText StationScreenTexts::Currency(const int32 Amount)
{
	return FText::Format(GetDefault<UGameLoopSettings>()->CurrencyFormat, FText::AsNumber(Amount, &FNumberFormattingOptions::DefaultNoGrouping()));
}

FText StationScreenTexts::ShopEmpty()
{
	return GetDefault<UGameLoopSettings>()->ShopEmptyText;
}

FText StationScreenTexts::MainContract()
{
	return GetDefault<UGameLoopSettings>()->MainContractText;
}

FText StationScreenTexts::Hints()
{
	return GetDefault<UGameLoopSettings>()->StationHints;
}

TArray<FText> StationScreenTexts::Lines(const ELobbyStationKind Kind, const int32 MetaCurrency)
{
	switch (Kind)
	{
	case ELobbyStationKind::MetaShop: return {Currency(MetaCurrency), ShopEmpty()};
	case ELobbyStationKind::Contracts: return {MainContract()};
	default: return {ComingSoon()};
	}
}

void SStationScreen::Construct(const FArguments& InArgs)
{
	Title = InArgs._Title;
	Lines = StationScreenTexts::Lines(InArgs._Kind, InArgs._MetaCurrency);
	FrameBrush = HudStyle::FrameBrush(EHudColor::Interactive);

	const TSharedRef<SVerticalBox> Body = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, HudStyle::Space(EHudSpace::Section))
		[
			SNew(STextBlock)
			.Font(HudStyle::Font(EHudFont::Heading))
			.ColorAndOpacity(HudStyle::Color(EHudColor::Interactive))
			.Text(Title)
		];
	for (const FText& Line : Lines)
	{
		Body->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, HudStyle::Space(EHudSpace::Row))
		[
			SNew(STextBlock)
			.Font(HudStyle::Font(EHudFont::Body))
			.ColorAndOpacity(HudStyle::Color(EHudColor::Text))
			.Text(Line)
		];
	}
	Body->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, HudStyle::Space(EHudSpace::Section), 0.f, 0.f)
	[
		SNew(STextBlock)
		.Font(HudStyle::Font(EHudFont::Small))
		.ColorAndOpacity(HudStyle::Color(EHudColor::TextDim))
		.Text(StationScreenTexts::Hints())
	];

	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SNew(SBorder)
		.BorderImage(&FrameBrush)
		.Padding(HudStyle::FramePadding() * HudStyle::Get().DialogPadding)
		[
			Body
		]
	];
}
