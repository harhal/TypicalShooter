// One hex cell of the core editor's cell grid: filled with its role's colour (empty = outline only), the anchor marked;
// a click is reported to the grid.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "LevelGen/Tiles/LevelTileCell.h"
#include "Widgets/SLeafWidget.h"

DECLARE_DELEGATE_TwoParams(FOnLevelCoreCellClicked, const FHhAxialCoord&, const FKey&);

class SLevelCoreCell : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLevelCoreCell) {}
		SLATE_ARGUMENT(FHhAxialCoord, Offset)
		/** The cell's role now; unset = not the core's. */
		SLATE_ATTRIBUTE(TOptional<ELevelTileCellRole>, Role)
		/** Puzzle slots of the prefab on this cell (a gold mark with their count). */
		SLATE_ATTRIBUTE(int32, SlotCount)
		/** Facings (0-5) of a structure's parts on this cell (a cyan arrow each). */
		SLATE_ATTRIBUTE(TArray<int32>, PartFacings)
		SLATE_EVENT(FOnLevelCoreCellClicked, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	const FHhAxialCoord& GetOffset() const { return Offset; }
	TOptional<ELevelTileCellRole> GetRole() const { return Role.Get(); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FVector2D ComputeDesiredSize(float) const override;

private:
	/** The anchor, the number of slots and the arrows of the parts; returns the last layer used. */
	int32 PaintMarks(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;

	FHhAxialCoord Offset;
	TAttribute<TOptional<ELevelTileCellRole>> Role;
	TAttribute<int32> SlotCount;
	TAttribute<TArray<int32>> PartFacings;
	FOnLevelCoreCellClicked OnClicked;
};
