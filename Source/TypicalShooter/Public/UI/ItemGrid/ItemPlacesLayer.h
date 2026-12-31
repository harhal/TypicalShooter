// The layer of the inventory grid under the items (ItemUpgrades R38, R38a): slots with the colours of their roles, places for upgrades, the
// built-in items of the slots.

#pragma once

#include "CoreMinimal.h"
#include "UI/ItemGrid/ItemGridDisplay.h"
#include "Widgets/SLeafWidget.h"

class FItemCellArt;

class TYPICALSHOOTER_API SItemPlacesLayer : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SItemPlacesLayer) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetDisplay(const FItemGridDisplay& InDisplay, float InHexSize);

	/** The icons in an empty cell: the role of its slot, what the ports around it take; none in a cell with an item. */
	TArray<FGameplayTag> GetMarks(const FHhAxialCoord& Location) const;

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	TSharedPtr<const FItemCellArt> Art;
	FItemGridDisplay Display;
	float HexSize = 1.f;
};
