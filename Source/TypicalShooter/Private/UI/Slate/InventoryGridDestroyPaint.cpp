// SInventoryGrid: the hold-to-destroy indicator (InventoryUI R-S11) - the item's cell filling up from the bottom.

#include "UI/Slate/InventoryGrid.h"

#include "UI/InventoryUISettings.h"
#include "UI/Slate/PowerGridOverlay.h"
#include "UI/Slate/SlatePolygon.h"
#include "UI/Style/HudStyle.h"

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
	const TOptional<FHhAxialCoord> Location = DestroyProgress > 0.f ? GetSlotLocation(DestroySlot) : TOptional<FHhAxialCoord>();
	if (Location)
	{
		const FVector2D Center = PowerGridOverlay::GetCellCenter(*Location, HexSize, Geometry.GetLocalSize());
		SlatePolygon::Fill(SlatePolygon::MakeHexFill(Center, UInventoryUISettings::Get().DestroyFillRadius * HexSize, DestroyProgress),
			HudStyle::Color(EHudColor::Danger).CopyWithNewOpacity(UInventoryUISettings::Get().DestroyFillOpacity), Geometry, OutDrawElements, LayerId);
	}
	return LayerId;
}
