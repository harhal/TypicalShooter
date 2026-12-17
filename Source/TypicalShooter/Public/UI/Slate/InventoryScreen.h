// The inventory screen's frame (InventoryUI R-S1): darkens the game, draws the corner panels' outlines and puts the parts
// into the places FInventoryScreenLayout gives them for the screen's size.

#pragma once

#include "CoreMinimal.h"
#include "UI/InventoryScreenLayout.h"
#include "Widgets/SCompoundWidget.h"

class SCanvas;

class TYPICALSHOOTER_API SInventoryScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SInventoryScreen)
		: _GridRadius(5)
		, _ContainerShown(false)
	{ }
		/** Rings of the player's grid, the locked ones included. */
		SLATE_ATTRIBUTE(int32, GridRadius)
		/** The container's panel and Take All appear only with a container; nothing else moves. */
		SLATE_ATTRIBUTE(bool, ContainerShown)
		SLATE_NAMED_SLOT(FArguments, Grid)
		SLATE_NAMED_SLOT(FArguments, Item)
		SLATE_NAMED_SLOT(FArguments, Character)
		SLATE_NAMED_SLOT(FArguments, Container)
		SLATE_NAMED_SLOT(FArguments, Stats)
		SLATE_NAMED_SLOT(FArguments, TakeAll)
		SLATE_NAMED_SLOT(FArguments, Destroy)
		SLATE_NAMED_SLOT(FArguments, Hints)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	const FInventoryScreenLayout& GetLayout() const { return Layout; }

	virtual void Tick(const FGeometry& AllottedGeometry, double InCurrentTime, float InDeltaTime) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	using FRectGetter = TFunction<FSlateRect(const FInventoryScreenLayout&)>;
	void Place(FRectGetter GetRect, const TSharedRef<SWidget>& Content, bool bContainerPart = false);
	EVisibility GetContainerPartVisibility() const;

	FInventoryScreenLayout Layout;
	TAttribute<int32> GridRadius;
	TAttribute<bool> ContainerShown;
	TSharedPtr<SCanvas> Canvas;
};
