// SInventoryGrid: the hold-to-destroy indicator (InventoryUI R-S11) - the hex outline of the item's cell filling up.

#include "UI/Slate/InventoryGrid.h"

#include "Rendering/DrawElements.h"
#include "UI/Slate/PowerGridOverlay.h"
#include "UI/Style/HudStyle.h"

namespace InventoryGridDestroyPaint
{
	constexpr float Thickness = 0.1f; // of the hex size
	constexpr float Radius = 0.9f;

	/** The first Fraction (0..1) of the closed outline of a pointy-top hex, clockwise from its top corner. */
	TArray<FVector2D> MakeOutline(const FVector2D& Center, const float HexSize, const float Fraction)
	{
		auto Corner = [&Center, HexSize](const int32 Index)
		{
			const float Angle = FMath::DegreesToRadians(60.f * Index - 90.f);
			return Center + Radius * HexSize * FVector2D(FMath::Cos(Angle), FMath::Sin(Angle));
		};
		const float Sides = 6.f * FMath::Clamp(Fraction, 0.f, 1.f);
		const int32 FullSides = FMath::FloorToInt32(Sides);
		TArray<FVector2D> Points;
		for (int32 Index = 0; Index <= FullSides; ++Index)
		{
			Points.Add(Corner(Index));
		}
		if (Sides > FullSides)
		{
			Points.Add(FMath::Lerp(Corner(FullSides), Corner(FullSides + 1), Sides - FullSides));
		}
		return Points;
	}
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
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, Geometry.ToPaintGeometry(), MakeOutline(Center, HexSize, DestroyProgress),
			ESlateDrawEffect::None, HudStyle::Color(EHudColor::Danger), false, HexSize * Thickness);
	}
	return LayerId;
}
