// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/InventoryItem/InventoryItem_View.h"
#include "UI/ItemGrid/ItemGridDisplay.h"
#include "UI/Slate/ItemUnderlay.h"
#include "Widgets/SCompoundWidget.h"

class FItemCellArt;
class SImage;

/**
 * Visual of one item in SInventoryGrid (ItemUpgrades R38b): a metal frame, a hexagon in the colour of the rarity with the icon, what its
 * ports take at their faces, count of a stack. Its name is in the item info panel only (InventoryUI R-S3). Input is handled by the grid.
 */
class TYPICALSHOOTER_API SInventoryGridItem : public SCompoundWidget, public IInventoryItem_View
{
public:
	SLATE_BEGIN_ARGS(SInventoryGridItem)
		: _HexSize(1.f)
		{
		}
		SLATE_ARGUMENT(float, HexSize)

	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);

	virtual void SetIcon(const FSlateBrush& InIconBrush) override;
	virtual void SetName(const FText& InName) override {} // shown by the item info panel
	virtual void SetDescription(const FText& InDescription) override;
	virtual void SetCount(int32 InCount) override;
	virtual void SetPowerInfo(const FItemPowerInfo& Info) override {}
	virtual void SetRarity(const TOptional<FItemRarityDisplay>& InRarity) override;

	void SetHexSize(float InHexSize);
	float GetIconSize() const;

	/** The number on the icon; empty for a single item. */
	FText GetCountText() const;

	const FSlateBrush& GetIconBrush() const { return IconBrush; }
	/** Colour of the hexagon around the icon; unset = no rarity. */
	TOptional<FLinearColor> GetFrameColor() const { return FrameColor; }

	/** Its ports and whether it works; unset = not known (yet). An item that works nowhere is dimmed. */
	void SetCell(const TOptional<FItemCellDisplay>& InCell);
	const TOptional<FItemCellDisplay>& GetCell() const { return Cell; }

	/** Underlay with the item's outputs; unset = the item is not on the power grid. */
	void SetUnderlay(const TOptional<FItemUnderlay>& InUnderlay);
	const TOptional<FItemUnderlay>& GetUnderlay() const { return Underlay; }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	TOptional<FLinearColor> FrameColor;
	TOptional<FItemUnderlay> Underlay;
	TOptional<FItemCellDisplay> Cell;
	TSharedPtr<const FItemCellArt> Art;

	/** SImage keeps a pointer to the brush, so the brush must live as long as the widget. */
	FSlateBrush IconBrush;
	int32 Count = 0;

	TSharedPtr<SImage> IconBrushWidget;
	float HexSize = 1.f;
};
