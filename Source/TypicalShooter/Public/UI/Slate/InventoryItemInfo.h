// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/InventoryItem/InventoryItem_View.h"
#include "UI/ItemInfo/ItemInfoDisplay.h"
#include "UI/PowerGrid/PowerGridDisplay.h"
#include "Widgets/SCompoundWidget.h"

class SHorizontalBox;
class SImage;
class SItemInfoLines;
class STextBlock;
class SVerticalBox;

/**
 * Item details panel, top to bottom: large icon, name, rarity and level, roles, description, numbers (ItemUpgrades R39). Empty (collapsed content) when no item is shown.
 */
class TYPICALSHOOTER_API SInventoryItemInfo : public SCompoundWidget, public IInventoryItem_View
{
public:
	SLATE_BEGIN_ARGS(SInventoryItemInfo)
		: _IconSize(0.f)
		, _InfoWidth(0.f)
	{ }
		SLATE_ARGUMENT(float, IconSize)
		/** Fixed panel width: long names / descriptions wrap into lines instead of widening the panel. */
		SLATE_ARGUMENT(float, InfoWidth)
		/** Little room: without the icon and the parts of the numbers. */
		SLATE_ATTRIBUTE(bool, Compact)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void SetIcon(const FSlateBrush& InIconBrush) override;
	virtual void SetName(const FText& InName) override;
	virtual void SetDescription(const FText& InDescription) override;
	virtual void SetCount(int32 InCount) override;
	virtual void SetPowerInfo(const FItemPowerInfo& Info) override;
	virtual void SetRarity(const TOptional<FItemRarityDisplay>& InRarity) override;

	/** What the item is in the builds of its inventory. */
	void SetBuildInfo(const FItemInfoDisplay& Info);
	const FItemInfoDisplay& GetBuildInfo() const { return BuildInfo; }

	bool HasItem() const { return Count > 0; }
	FText GetDisplayedName() const;
	FLinearColor GetNameColor() const;
	/** Rarity line under the name; empty when the item has no rarity. */
	FText GetDisplayedRarity() const;
	FText GetDisplayedDescription() const;
	const FItemPowerInfo& GetPowerInfo() const { return PowerInfo; }
	/** Text lines of the power section: type, power, one per effect step (0 when hidden). */
	int32 GetNumPowerLines() const { return NumPowerLines; }
	bool IsPowerStepHighlighted(int32 StepIndex) const;

private:
	FSlateBrush IconBrush;
	FText Name;
	int32 Count = 0;

	TSharedPtr<SImage> IconImage;
	TSharedPtr<STextBlock> NameText;
	TSharedPtr<STextBlock> RarityText;
	TOptional<FItemRarityDisplay> Rarity;
	TSharedPtr<STextBlock> DescriptionText;

	void UpdateName();
	void RebuildPowerLines();

	FItemInfoDisplay BuildInfo;
	TSharedPtr<SHorizontalBox> Roles;
	TSharedPtr<SItemInfoLines> BuildLines;

	FItemPowerInfo PowerInfo;
	int32 NumPowerLines = 0;
	TSharedPtr<SVerticalBox> PowerLines;
};
