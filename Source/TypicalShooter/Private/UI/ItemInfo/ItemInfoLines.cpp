#include "UI/ItemInfo/ItemInfoLines.h"

#include "UI/ItemInfo/ItemInfoSettings.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SWrapBox.h"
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
	AddPorts(Display.Ports);
	for (const FText& Trait : Display.Traits)
	{
		AddText(Trait, HudStyle::Color(EHudColor::Interactive));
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

void SItemInfoLines::AddPorts(const TArray<FItemInfoTag>& Ports)
{
	if (Ports.IsEmpty())
	{
		return;
	}
	const TSharedRef<SWrapBox> Names = SNew(SWrapBox).UseAllottedSize(true);
	const auto Add = [&Names](const FText& Text, const FLinearColor& Color)
	{
		Names->AddSlot()
		.Padding(FMargin(0.f, 0.f, HudStyle::Space(EHudSpace::Row), 0.f))
		[
			SNew(STextBlock)
			.Text(Text)
			.Font(HudStyle::Font(EHudFont::Tiny))
			.ColorAndOpacity(Color)
		];
	};
	Add(UItemInfoSettings::Get().PortsText, HudStyle::Color(EHudColor::TextDim));
	for (const FItemInfoTag& Port : Ports)
	{
		Add(Port.Name, Port.Color);
	}
	Lines->AddSlot().AutoHeight()[ Names ];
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
