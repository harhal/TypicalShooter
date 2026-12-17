// SInventoryGrid: the hold-to-destroy indicator (InventoryUI R-S11) - the item's cell filling up from the bottom.

#include "UI/Slate/InventoryGrid.h"

#include "UI/Slate/PowerGridOverlay.h"
#include "UI/Slate/SlatePolygon.h"
#include "UI/Style/HudStyle.h"

namespace InventoryGridDestroyPaint
{
	constexpr float Radius = 0.94f; // of the hex size: the cell's frame stays visible
	constexpr float Opacity = 0.65f; // the item stays visible
}

void SInventoryGrid::SetDestroyProgress(const FGuid& SlotGuid, const float Progress)
{
	const float NewProgress = ItemWidgets.Contains(SlotGuid) ? Progress : 0.f;
	if (DestroySlot != SlotGuid || DestroyProgress != NewProgress)
	{
		DestroySlot = SlotGuid;
		DestroyProgress = NewProgress;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

int32 SInventoryGrid::PaintDestroyProgress(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, const int32 LayerId) const
{
	using namespace InventoryGridDestroyPaint;
	const TOptional<FHhAxialCoord> Location = DestroyProgress > 0.f ? GetSlotLocation(DestroySlot) : TOptional<FHhAxialCoord>();
	if (Location)
	{
		const FVector2D Center = PowerGridOverlay::GetCellCenter(*Location, HexSize, Geometry.GetLocalSize());
		SlatePolygon::Fill(SlatePolygon::MakeHexFill(Center, Radius * HexSize, DestroyProgress),
			HudStyle::Color(EHudColor::Danger).CopyWithNewOpacity(Opacity), Geometry, OutDrawElements, LayerId);
	}
	return LayerId;
}
