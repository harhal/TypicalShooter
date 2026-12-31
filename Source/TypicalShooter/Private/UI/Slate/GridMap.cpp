#include "UI/Slate/GridMap.h"

#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/InventoryCellMetrics.h"
#include "UI/ItemGrid/ItemCellArt.h"
#include "UI/ItemGrid/ItemCellPainter.h"
#include "UI/Slate/SlatePolygon.h"
#include "UI/Style/HudColors.h"

void SGridMap::Construct(const FArguments& InArgs)
{
	Clock = InArgs._Clock;
	Art = FItemCellArt::Get();
	SetVisibility(EVisibility::HitTestInvisible);
}

void SGridMap::SetMap(const FGridMap& InMap)
{
	Map = InMap;
	PushTime = Clock ? Clock() : 0.0;
	Invalidate(EInvalidateWidgetReason::Layout);
}

FLinearColor SGridMap::GetCellColor(const FGridMapCell& Cell) const
{
	const UCombatHudSettings& Look = UCombatHudSettings::Get();
	if (!Cell.bOpen)
	{
		return Look.MapClosedColor;
	}
	return Cell.Item.Get(Look.MapEmptyColor);
}

FVector2D SGridMap::ComputeDesiredSize(float) const
{
	if (Map.Cells.IsEmpty())
	{
		return FVector2D::ZeroVector;
	}
	// From the centre to the rightmost and to the lowest cell, with half of a cell.
	const FInventoryCellMetrics Metrics(UCombatHudSettings::Get().MapHexSize);
	const FVector2D Right = Metrics.GetCellCenter(FHhAxialCoord(Map.Radius, 0), FVector2D::ZeroVector);
	const FVector2D Low = Metrics.GetCellCenter(FHhAxialCoord(0, Map.Radius), FVector2D::ZeroVector);
	const float HexSize = UCombatHudSettings::Get().MapHexSize;
	return 2.0 * FVector2D(FMath::Abs(Right.X) + HexSize, FMath::Abs(Low.Y) + HexSize);
}

int32 SGridMap::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, const int32 LayerId, const FWidgetStyle& InWidgetStyle, const bool bParentEnabled) const
{
	const UCombatHudSettings& Look = UCombatHudSettings::Get();
	const FItemCellPainter Painter{ *Art, AllottedGeometry, OutDrawElements, Look.MapHexSize, InWidgetStyle.GetColorAndOpacityTint().A };
	const auto Center = [&](const FHhAxialCoord& Location) { return FInventoryCellMetrics(Look.MapHexSize).GetCellCenter(Location, AllottedGeometry.GetLocalSize()); };
	const auto Fill = [&](const FHhAxialCoord& Location, const float Fraction, const FLinearColor& Color, const int32 Layer)
	{
		SlatePolygon::Fill(SlatePolygon::MakeHexFill(Center(Location), Look.MapHexSize * Look.MapCellFill, Fraction),
			Color.CopyWithNewOpacity(Color.A * Painter.Opacity), AllottedGeometry, OutDrawElements, Layer);
	};
	const int32 HeatLayer = LayerId + 1;
	const int32 OutageLayer = HeatLayer + 1;
	int32 SlotLayer = OutageLayer;
	for (const FGridMapCell& Cell : Map.Cells)
	{
		Fill(Cell.Location, 1.f, GetCellColor(Cell), LayerId);
		if (Cell.bDisabled)
		{
			SlotLayer = FMath::Max(SlotLayer, Painter.PaintDisabled(Center(Cell.Location), OutageLayer));
		}
		if (Cell.bProtected)
		{
			SlotLayer = FMath::Max(SlotLayer, Painter.PaintProtected(Center(Cell.Location), OutageLayer));
		}
	}
	for (const FGridMapSlot& Slot : Map.Slots)
	{
		const bool bJammed = IsJammed(Slot);
		const FLinearColor HeatColor = HudColors::ForSlotHeat(bJammed);
		Fill(Slot.Location, GetHeatFraction(Slot), HeatColor.CopyWithNewOpacity(Look.MapHeatOpacity), HeatLayer);
		Painter.PaintOutline(Center(Slot.Location), Look.MapHexSize, 1.f, bJammed ? HeatColor : Slot.Color, SlotLayer);
	}
	return SlotLayer + 1;
}
