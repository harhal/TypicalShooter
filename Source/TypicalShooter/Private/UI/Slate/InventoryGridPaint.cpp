// SInventoryGrid: what is drawn over the items - the disabled and protected cells (IchorAndBomb R25, R26), the padlocks of the closed
// cells (InventoryUI R-S2) and the hold-to-destroy indicator, the item's cell filling up from the bottom (R-S11).

#include "UI/Slate/InventoryGrid.h"

#include "HhGridFunctions.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UI/InventoryCellMetrics.h"
#include "UI/InventoryUISettings.h"
#include "UI/ItemGrid/ItemCellArt.h"
#include "UI/ItemGrid/ItemCellPainter.h"
#include "UI/Slate/SlatePolygon.h"
#include "UI/Style/HudStyle.h"

int32 SInventoryGrid::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, const int32 LayerId, const FWidgetStyle& InWidgetStyle, const bool bParentEnabled) const
{
	const int32 ChildrenLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	const int32 FillLayer = PaintDestroyProgress(AllottedGeometry, OutDrawElements, PaintOutage(AllottedGeometry, OutDrawElements, ChildrenLayer + 1));
	return PaintLocks(AllottedGeometry, OutDrawElements, FillLayer + 1);
}

int32 SInventoryGrid::PaintOutage(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, const int32 LayerId) const
{
	const FItemCellPainter Painter{ *FItemCellArt::Get(), Geometry, OutDrawElements, HexSize };
	const FInventoryCellMetrics Metrics(HexSize);
	int32 Top = LayerId;
	for (const FHhAxialCoord& Cell : ItemGrid.Disabled)
	{
		Top = FMath::Max(Top, Painter.PaintDisabled(Metrics.GetCellCenter(Cell, Geometry.GetLocalSize()), LayerId));
	}
	for (const FHhAxialCoord& Cell : ItemGrid.Protected)
	{
		Top = FMath::Max(Top, Painter.PaintProtected(Metrics.GetCellCenter(Cell, Geometry.GetLocalSize()), LayerId));
	}
	return Top;
}

bool SInventoryGrid::IsLockedCell(const FHhAxialCoord& Location) const
{
	return UHhGridFunctions::GetHexDistance(Location, FHhAxialCoord(0, 0)) <= ShownRadius && !IsInGrid(Location);
}

int32 SInventoryGrid::PaintLocks(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, const int32 LayerId) const
{
	const UInventoryUISettings& Settings = UInventoryUISettings::Get();
	const FLinearColor Color = HudStyle::Color(EHudColor::TextDim).CopyWithNewOpacity(Settings.LockOpacity);
	const float Unit = FMath::Max(1.f, FMath::RoundToFloat(HexSize / Settings.LockPixelsPerHex));
	for (int32 N = 0; N < NumCells; ++N)
	{
		const FHhAxialCoord Location = UHhGridFunctions::MakeHexAxialCoordFromSpiral(N);
		if (!IsLockedCell(Location))
		{
			continue;
		}
		const FVector2D Center = FInventoryCellMetrics(HexSize).GetCellCenter(Location, Geometry.GetLocalSize());
		for (const FBox2D& Part : Settings.LockParts)
		{
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
				Geometry.ToPaintGeometry(Part.GetSize() * Unit, FSlateLayoutTransform(Center + Part.Min * Unit)),
				HudStyle::WhiteBrush(), ESlateDrawEffect::None, Color);
		}
	}
	return LayerId;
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
	const TOptional<FHhAxialCoord> Location = DestroyProgress > 0.f ? GetSlotLocation(DestroySlot) : TOptional<FHhAxialCoord>();
	if (Location)
	{
		const FVector2D Center = FInventoryCellMetrics(HexSize).GetCellCenter(*Location, Geometry.GetLocalSize());
		SlatePolygon::Fill(SlatePolygon::MakeHexFill(Center, UInventoryUISettings::Get().DestroyFillRadius * HexSize, DestroyProgress),
			HudStyle::Color(EHudColor::Danger).CopyWithNewOpacity(UInventoryUISettings::Get().DestroyFillOpacity), Geometry, OutDrawElements, LayerId);
	}
	return LayerId;
}
