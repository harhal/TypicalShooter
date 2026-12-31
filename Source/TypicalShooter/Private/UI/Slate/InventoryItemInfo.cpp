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
#include "Widgets/Layout/SWrapBox.h"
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
			.FillWidth(1.f)
			[
				SAssignNew(Tags, SWrapBox)
				.UseAllottedSize(true)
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

void SInventoryItemInfo::SetRarity(const TOptional<FItemRarityDisplay>& InRarity)
{
	Rarity = InRarity;
	RarityText->SetText(Rarity ? FText::Format(UItemInfoSettings::Get().RarityFormat, Rarity->Name, FText::AsNumber(Rarity->Level)) : FText::GetEmpty());
}

void SInventoryItemInfo::SetBuildInfo(const FItemInfoDisplay& Info)
{
	BuildInfo = Info;
	BuildLines->SetDisplay(Info);
	Tags->ClearChildren();
	TArray<FItemInfoTag> Shown = Info.Roles;
	Shown.Append(Info.Kinds);
	for (const FItemInfoTag& Each : Shown)
	{
		Tags->AddSlot()
		.Padding(FMargin(0.f, 0.f, HudStyle::Space(EHudSpace::Block), 0.f))
		[
			SNew(STextBlock)
			.Text(Each.Name)
			.Font(HudStyle::Font(EHudFont::Small))
			.ColorAndOpacity(Each.Color)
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
