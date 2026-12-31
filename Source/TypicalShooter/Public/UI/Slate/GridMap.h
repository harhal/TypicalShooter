// Combat HUD view of the inventory grid (IGridMap_View, IchorAndBomb R25, R27): a small map of its cells, nothing to click. Between pushes
// the heat of the slots falls by itself, by the clock given.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/GridMap_View.h"
#include "Widgets/SLeafWidget.h"

class FItemCellArt;

class TYPICALSHOOTER_API SGridMap : public SLeafWidget, public IGridMap_View
{
public:
	SLATE_BEGIN_ARGS(SGridMap) {}
		/** Seconds of the game: a paused game does not cool. */
		SLATE_ARGUMENT(TFunction<double()>, Clock)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void SetMap(const FGridMap& InMap) override;

	const FGridMap& GetMap() const { return Map; }
	/** Fill of a cell without what is drawn over it. */
	FLinearColor GetCellColor(const FGridMapCell& Cell) const;
	/** Share of the limit at this moment. */
	float GetHeatFraction(const FGridMapSlot& Slot) const { return Slot.Heat.GetFraction(GetElapsed()); }
	bool IsJammed(const FGridMapSlot& Slot) const { return Slot.Heat.IsJammed(GetElapsed()); }

	// SWidget
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	/** Seconds since the push. */
	float GetElapsed() const { return Clock ? static_cast<float>(Clock() - PushTime) : 0.f; }

	FGridMap Map;
	double PushTime = 0.0;
	TFunction<double()> Clock;
	TSharedPtr<const FItemCellArt> Art;
};
