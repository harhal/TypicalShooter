#include "Story/ComicScreen.h"

#include "Engine/Texture2D.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SComicScreen::Construct(const FArguments& InArgs)
{
	PageBrush = *HudStyle::WhiteBrush();
	PageBrush.ImageSize = InArgs._PageSize;
	const float Width = InArgs._PageSize.X;
	const FMargin Gap(0.f, HudStyle::Space(EHudSpace::Section), 0.f, 0.f);
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(HudStyle::WhiteBrush())
		.BorderBackgroundColor(HudStyle::Color(EHudColor::Panel).CopyWithNewOpacity(1.f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SAssignNew(PageImage, SImage).Image(&PageBrush)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(Gap)
			[
				SAssignNew(TextBlock, STextBlock)
				.Font(HudStyle::Font(EHudFont::Body))
				.ColorAndOpacity(HudStyle::Color(EHudColor::Text))
				.Justification(ETextJustify::Center)
				.WrapTextAt(Width)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(Gap)
			[
				SAssignNew(PageNumberBlock, STextBlock)
				.Font(HudStyle::Font(EHudFont::Small))
				.ColorAndOpacity(HudStyle::Color(EHudColor::TextDim))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(Gap)
			[
				SAssignNew(HintsBlock, STextBlock)
				.Font(HudStyle::Font(EHudFont::Small))
				.ColorAndOpacity(HudStyle::Color(EHudColor::Interactive))
			]
		]
	];
}

void SComicScreen::ShowPage(UTexture2D* Image, const FText& Text, const FText& PageNumber, const FText& Hints)
{
	PageBrush.SetResourceObject(Image);
	PageBrush.TintColor = Image ? FLinearColor::White : HudStyle::Color(EHudColor::TextDim);
	PageImage->Invalidate(EInvalidateWidgetReason::Paint);
	TextBlock->SetText(Text);
	PageNumberBlock->SetText(PageNumber);
	HintsBlock->SetText(Hints);
}

FText SComicScreen::GetText() const
{
	return TextBlock->GetText();
}

FText SComicScreen::GetPageNumber() const
{
	return PageNumberBlock->GetText();
}

FText SComicScreen::GetHints() const
{
	return HintsBlock->GetText();
}
