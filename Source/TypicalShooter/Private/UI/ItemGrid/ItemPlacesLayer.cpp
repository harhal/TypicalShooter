#include "UI/ItemGrid/ItemPlacesLayer.h"

#include "InventoryItem.h"
#include "UI/InventoryCellMetrics.h"
#include "UI/ItemGrid/ItemCellArt.h"
#include "UI/ItemGrid/ItemCellPainter.h"
#include "UI/ItemGrid/ItemCellSettings.h"
#include "UI/Slate/PowerGridOverlay.h"
#include "UI/Style/HudStyle.h"

void SItemPlacesLayer::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::HitTestInvisible);
	Art = FItemCellArt::Get();
}

void SItemPlacesLayer::SetDisplay(const FItemGridDisplay& InDisplay, const float InHexSize)
{
	Display = InDisplay;
	HexSize = InHexSize;
	Invalidate(EInvalidateWidgetReason::Paint);
}

TArray<FGameplayTag> SItemPlacesLayer::GetMarks(const FHhAxialCoord& Location) const
{
	TArray<FGameplayTag> Marks;
	if (Display.FindCell(Location))
	{
		return Marks;
	}
	for (const FItemSlotDisplay& Slot : Display.Slots)
	{
		if (Slot.Location == Location)
		{
			Marks.AddUnique(Slot.Role);
		}
	}
	for (const FItemPlaceDisplay& Place : Display.Places)
	{
		if (Place.Location == Location)
		{
			for (const FGameplayTag& Takes : Place.Takes)
			{
				Marks.AddUnique(Takes);
			}
		}
	}
	return Marks;
}

int32 SItemPlacesLayer::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, const int32 LayerId, const FWidgetStyle& InWidgetStyle, const bool bParentEnabled) const
{
	const UItemCellSettings& Look = UItemCellSettings::Get();
	const FItemCellPainter Painter{ *Art, AllottedGeometry, OutDrawElements, HexSize, InWidgetStyle.GetColorAndOpacityTint().A };
	const FItemCellPainter Faint{ *Art, AllottedGeometry, OutDrawElements, HexSize, Painter.Opacity * Look.PlaceOpacity };
	auto Center = [this, &AllottedGeometry](const FHhAxialCoord& Location) { return PowerGridOverlay::GetCellCenter(Location, HexSize, AllottedGeometry.GetLocalSize()); };

	for (const FItemPlaceDisplay& Place : Display.Places)
	{
		Faint.PaintOutline(Center(Place.Location), HexSize * Look.PlaceOutline, Look.PlaceDash, HudStyle::Color(EHudColor::Text), LayerId);
		Faint.PaintTakes(Center(Place.Location), GetMarks(Place.Location), LayerId);
	}
	for (const FItemSlotDisplay& Slot : Display.Slots)
	{
		const FItemCellArt::FTagArt* Role = Art->Find(Slot.Role);
		Painter.PaintOutline(Center(Slot.Location), HexSize * Look.SlotOutline, 1.f, Role ? Role->Color : HudStyle::Color(EHudColor::TextDim), LayerId);
		const bool bIsPlace = Display.Places.ContainsByPredicate([&Slot](const FItemPlaceDisplay& Place) { return Place.Location == Slot.Location; });
		if (!bIsPlace)
		{
			Faint.PaintTakes(Center(Slot.Location), GetMarks(Slot.Location), LayerId);
		}
	}
	int32 Top = LayerId + 1;
	for (const FItemCellDisplay& Cell : Display.Cells)
	{
		if (const UInventoryItem* Item = Cell.bBuiltIn ? Cell.Item.Get() : nullptr)
		{
			const int32 Inside = Painter.PaintFrame(Center(Cell.Location), Cell.Rarity, LayerId + 1);
			const FSlateBrush Icon = Item->GetItemIcon();
			Painter.PaintIcon(Center(Cell.Location), Icon, FInventoryCellMetrics(HexSize).GetIconSize(false), FLinearColor::White, Inside);
			Top = Painter.PaintPorts(Center(Cell.Location), Cell.Ports, Inside);
		}
	}
	return Top;
}
