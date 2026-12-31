#include "UI/ItemInfo/ItemInfoLines.h"

#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SItemInfoLines::Construct(const FArguments& InArgs)
{
	PartsVisibility = TAttribute<EVisibility>::CreateLambda([Compact = InArgs._Compact]()
	{
		return Compact.Get(false) ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
	});
	ChildSlot
	[
		SAssignNew(Lines, SVerticalBox)
	];
}

void SItemInfoLines::SetDisplay(const FItemInfoDisplay& Display)
{
	Lines->ClearChildren();
	for (const FItemCompareBase& Base : Display.Compared)
	{
		AddText(Base.Name, HudStyle::Color(EHudColor::Interactive));
		for (const FItemCompareRow& Row : Base.Rows)
		{
			AddNumber(Row.Name, Row.Change);
		}
		AddGap();
	}
	if (!Display.Compared.IsEmpty())
	{
		return;
	}
	for (const FItemInfoNumber& Number : Display.Numbers)
	{
		AddNumber(Number.Name, Number.Value);
		if (!Number.Parts.IsEmpty())
		{
			AddText(Number.Parts, HudStyle::Color(EHudColor::TextDim), PartsVisibility);
		}
	}
	for (const FItemInfoGain& Gain : Display.Gains)
	{
		AddGap();
		AddText(Gain.Needs, HudColors::ForCondition(Gain.bWorks));
		AddText(Gain.Gives, HudColors::ForCondition(Gain.bWorks));
	}
}

void SItemInfoLines::AddNumber(const FText& Name, const FText& Value)
{
	Lines->AddSlot()
	.AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		[
			SNew(STextBlock)
			.Text(Name)
			.AutoWrapText(true)
			.Font(HudStyle::Font(EHudFont::Small))
			.ColorAndOpacity(HudStyle::Color(EHudColor::Text))
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(STextBlock)
			.Text(Value)
			.Font(HudStyle::Font(EHudFont::Small))
			.ColorAndOpacity(HudStyle::Color(EHudColor::Player))
		]
	];
}

void SItemInfoLines::AddText(const FText& Text, const FLinearColor& Color, const TAttribute<EVisibility>& InVisibility)
{
	Lines->AddSlot()
	.AutoHeight()
	[
		SNew(STextBlock)
		.Text(Text)
		.Font(HudStyle::Font(EHudFont::Tiny))
		.ColorAndOpacity(Color)
		.AutoWrapText(true)
		.Visibility(InVisibility)
	];
}

void SItemInfoLines::AddGap()
{
	Lines->AddSlot()
	.AutoHeight()
	[
		SNew(SSpacer)
		.Size(FVector2D(0.f, HudStyle::Space(EHudSpace::Row)))
	];
}
