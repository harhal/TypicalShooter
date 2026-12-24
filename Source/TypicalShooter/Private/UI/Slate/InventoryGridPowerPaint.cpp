// SInventoryGrid: the power grid drawn over the items (power grid R16) - links as circuit board traces with contact
// pads (Docs/Features/HudStyle.md R5), power / slot labels in the HUD style font.

#include "UI/Slate/InventoryGrid.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UI/InventoryCellMetrics.h"
#include "UI/PowerGrid/PowerGridTrace.h"
#include "UI/Slate/PowerGridOverlay.h"
#include "UI/Style/HudStyle.h"

namespace InventoryGridPowerPaint
{
	void DrawText(FSlateWindowElementList& Elements, const int32 Layer, const FGeometry& Geometry, const FText& Text,
		const FSlateFontInfo& Font, const FVector2D& Center, const FLinearColor& Color)
	{
		const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		const FVector2D Size = Measure->Measure(Text, Font);
		FSlateDrawElement::MakeText(Elements, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Center - Size * 0.5f)),
			Text, Font, ESlateDrawEffect::None, Color);
	}

	void DrawPad(FSlateWindowElementList& Elements, const int32 Layer, const FGeometry& Geometry, const FVector2D& Center,
		const float PadSize, const FLinearColor& Color)
	{
		const FVector2D Size(PadSize, PadSize);
		FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Center - Size * 0.5f)),
			HudStyle::WhiteBrush(), ESlateDrawEffect::None, Color);
	}

	/** A PCB track between two neighbouring cells beside the spokes (U2): whole-pixel polyline (no anti-aliasing), a pad at each end. */
	void DrawTrace(FSlateWindowElementList& Elements, const int32 Layer, const FGeometry& Geometry,
		const FVector2D& FromCenter, const FVector2D& ToCenter, const FInventoryCellMetrics& Metrics, const FLinearColor& Color)
	{
		const TArray<FVector2D> Points = PowerGridTrace::RouteBeside(FromCenter, ToCenter);
		FSlateDrawElement::MakeLines(Elements, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, false, Metrics.GetLineThickness());
		DrawPad(Elements, Layer, Geometry, Points[0], Metrics.GetPadSize(), Color);
		DrawPad(Elements, Layer, Geometry, Points.Last(), Metrics.GetPadSize(), Color);
	}
}

void SInventoryGrid::SetPowerGrid(const FPowerGridDisplay& Display)
{
	if (!(PowerGrid == Display))
	{
		PowerGrid = Display;
		ApplyUnderlays();
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

int32 SInventoryGrid::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, const int32 LayerId, const FWidgetStyle& InWidgetStyle, const bool bParentEnabled) const
{
	const int32 ChildrenLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	const int32 FillLayer = PaintDestroyProgress(AllottedGeometry, OutDrawElements, ChildrenLayer + 1); // under the labels
	return PaintPowerGrid(AllottedGeometry, OutDrawElements, PaintLocks(AllottedGeometry, OutDrawElements, FillLayer + 1));
}

int32 SInventoryGrid::PaintPowerGrid(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, const int32 LayerId) const
{
	using namespace InventoryGridPowerPaint;
	if (!FSlateApplication::IsInitialized())
	{
		return LayerId;
	}
	const FInventoryCellMetrics Metrics(HexSize);
	const FVector2D Size = Geometry.GetLocalSize();
	auto Center = [this, &Size](const FHhAxialCoord& Coord) { return PowerGridOverlay::GetCellCenter(Coord, HexSize, Size); };

	for (const FPowerLinkDisplay& Link : PowerGrid.Links)
	{
		DrawTrace(OutDrawElements, LayerId, Geometry, Center(Link.From), Center(Link.To), Metrics,
			Link.bPowered ? PowerGridOverlay::PoweredColor() : PowerGridOverlay::UnpoweredColor());
	}

	const FSlateFontInfo Font = Metrics.GetLabelFont();
	for (const FPowerCellDisplay& Cell : PowerGrid.Cells)
	{
		// Open faces are drawn by the item's own underlay (SInventoryGridItem), under its icon.
		const FLinearColor Color = Cell.bPowered ? PowerGridOverlay::PoweredColor() : PowerGridOverlay::UnpoweredColor();
		DrawText(OutDrawElements, LayerId + 1, Geometry, PowerGridOverlay::GetPowerLabel(Cell), Font,
			Center(Cell.Location) + FVector2D(0.f, Metrics.GetLabelOffset()), Color);
	}

	if (PowerGrid.bShowSlots)
	{
		for (const EReceiverSlot Slot : ReceiverSlots::GetAll())
		{
			const FHhAxialCoord Location = ReceiverSlots::GetLocation(Slot);
			DrawText(OutDrawElements, LayerId + 1, Geometry, PowerGridOverlay::GetSlotLabel(Location), Font,
				Center(Location) - FVector2D(0.f, Metrics.GetLabelOffset()), PowerGridOverlay::SlotColor());
		}
	}
	return LayerId + 1;
}
