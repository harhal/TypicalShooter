// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Slate/InventoryItemInfo.h"

#include "UI/InventoryUISettings.h"
#include "UI/ItemInfo/ItemInfoLines.h"
#include "UI/ItemInfo/ItemInfoSettings.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"

#include "SlateOptMacros.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Text/STextBlock.h"

BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION

void SInventoryItemInfo::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SScaleBox) // a text longer than the panel gets smaller instead of cut off
		.Stretch(EStretch::ScaleToFit)
		.StretchDirection(EStretchDirection::DownOnly)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Visibility_Lambda([this]() { return HasItem() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
		[
		SNew(SBox)
		.WidthOverride(InArgs._InfoWidth)
		[
		SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(InArgs._IconSize)
			.HeightOverride(InArgs._IconSize)
			.Visibility_Lambda([Compact = InArgs._Compact]() { return Compact.Get(false) ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			[
				SNew(SScaleBox)
				.Stretch(EStretch::ScaleToFit)
				[
					SAssignNew(IconImage, SImage)
					.Image(&IconBrush)
				]
			]
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, HudStyle::Space(EHudSpace::Block), 0.f, HudStyle::Space(EHudSpace::Row)))
		[
			SAssignNew(NameText, STextBlock)
			.Font(HudStyle::Font(EHudFont::Heading))
			.ColorAndOpacity_Lambda([this]() { return FSlateColor(GetNameColor()); })
			.WrapTextAt(InArgs._InfoWidth)
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 0.f, 0.f, HudStyle::Space(EHudSpace::Row)))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(0.f, 0.f, HudStyle::Space(EHudSpace::Block), 0.f))
			[
				SAssignNew(RarityText, STextBlock)
				.Font(HudStyle::Font(EHudFont::Small))
				.ColorAndOpacity_Lambda([this]() { return FSlateColor(GetNameColor()); })
				.Visibility_Lambda([this]() { return Rarity ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SAssignNew(Roles, SHorizontalBox)
			]
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SAssignNew(DescriptionText, STextBlock)
			.Font(HudStyle::Font(EHudFont::Body))
			.ColorAndOpacity(HudStyle::Color(EHudColor::Text))
			.WrapTextAt(InArgs._InfoWidth)
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, HudStyle::Space(EHudSpace::Block), 0.f, 0.f))
		[
			SAssignNew(BuildLines, SItemInfoLines)
			.Compact(InArgs._Compact)
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, HudStyle::Space(EHudSpace::Block), 0.f, 0.f))
		[
			SAssignNew(PowerLines, SVerticalBox)
		]
		]
		]
	];
}

END_SLATE_FUNCTION_BUILD_OPTIMIZATION

void SInventoryItemInfo::SetIcon(const FSlateBrush& InIconBrush)
{
	IconBrush = InIconBrush;
	IconImage->SetImage(&IconBrush);
	IconImage->SetVisibility(IconBrush.GetResourceObject() ? EVisibility::HitTestInvisible : EVisibility::Hidden);
}

void SInventoryItemInfo::SetName(const FText& InName)
{
	Name = InName;
	UpdateName();
}

void SInventoryItemInfo::UpdateName()
{
	NameText->SetText(Count > 1 ? FText::Format(UInventoryUISettings::Get().StackNameFormat, Name, FText::AsNumber(Count)) : Name);
}

void SInventoryItemInfo::SetDescription(const FText& InDescription)
{
	DescriptionText->SetText(InDescription);
}

void SInventoryItemInfo::SetCount(const int32 InCount)
{
	Count = InCount;
	UpdateName();
}

FText SInventoryItemInfo::GetDisplayedName() const
{
	return NameText->GetText();
}

FText SInventoryItemInfo::GetDisplayedDescription() const
{
	return DescriptionText->GetText();
}

void SInventoryItemInfo::SetPowerInfo(const FItemPowerInfo& Info)
{
	PowerInfo = Info;
	RebuildPowerLines();
}

void SInventoryItemInfo::RebuildPowerLines()
{
	PowerLines->ClearChildren();
	NumPowerLines = 0;
	auto AddLine = [this](const FText& Text, const FSlateFontInfo& Font, const FLinearColor& Color)
	{
		PowerLines->AddSlot()
		.AutoHeight()
		[
			SNew(STextBlock)
			.Text(Text)
			.Font(Font)
			.ColorAndOpacity(Color)
			.AutoWrapText(true)
		];
		++NumPowerLines;
	};
	if (!PowerInfo.TypeText.IsEmpty())
	{
		AddLine(PowerInfo.TypeText, HudStyle::Font(EHudFont::Small), HudStyle::Color(EHudColor::Text));
		AddLine(PowerInfo.PowerText, HudStyle::Font(EHudFont::Small), HudStyle::Color(EHudColor::Text));
	}
	if (!PowerInfo.CurseName.IsEmpty())
	{
		// A cursed receiver is marked (receiver abilities R20).
		AddLine(PowerInfo.CurseName, HudStyle::Font(EHudFont::Small), HudColors::ForCurse());
		AddLine(PowerInfo.CurseText, HudStyle::Font(EHudFont::Small), HudColors::ForCurse());
	}
	for (int32 Index = 0; Index < PowerInfo.Steps.Num(); ++Index)
	{
		// Reached steps stand out; the rest are dimmed (R16).
		const bool bReached = IsPowerStepHighlighted(Index);
		AddLine(PowerInfo.Steps[Index].Text, HudStyle::Font(EHudFont::Small), HudColors::ForPowerStep(bReached));
	}
}

bool SInventoryItemInfo::IsPowerStepHighlighted(const int32 StepIndex) const
{
	return PowerInfo.Steps.IsValidIndex(StepIndex) && PowerInfo.Steps[StepIndex].bReached;
}

void SInventoryItemInfo::SetRarity(const TOptional<FItemRarityDisplay>& InRarity)
{
	Rarity = InRarity;
	RarityText->SetText(Rarity ? FText::Format(UItemInfoSettings::Get().RarityFormat, Rarity->Name, FText::AsNumber(Rarity->Level)) : FText::GetEmpty());
}

void SInventoryItemInfo::SetBuildInfo(const FItemInfoDisplay& Info)
{
	BuildInfo = Info;
	BuildLines->SetDisplay(Info);
	Roles->ClearChildren();
	for (const FItemInfoRole& Role : Info.Roles)
	{
		Roles->AddSlot()
		.AutoWidth()
		.Padding(FMargin(0.f, 0.f, HudStyle::Space(EHudSpace::Block), 0.f))
		[
			SNew(STextBlock)
			.Text(Role.Name)
			.Font(HudStyle::Font(EHudFont::Small))
			.ColorAndOpacity(Role.Color)
		];
	}
}

FLinearColor SInventoryItemInfo::GetNameColor() const
{
	return Rarity ? Rarity->Color : HudStyle::Color(EHudColor::Text);
}

FText SInventoryItemInfo::GetDisplayedRarity() const
{
	return RarityText->GetText();
}
