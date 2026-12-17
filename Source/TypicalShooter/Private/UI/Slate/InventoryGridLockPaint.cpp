// SInventoryGrid: the padlocks of the cells waiting for a capacity upgrade (InventoryUI R-S2).

#include "UI/Slate/InventoryGrid.h"

#include "HhGridFunctions.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UI/Slate/PowerGridOverlay.h"
#include "UI/Style/HudStyle.h"

namespace InventoryGridLockPaint
{
	constexpr float Opacity = 0.45f;
	/** Pixel art padlock, in "pixels" of 1/16 of the hex size around the cell centre: top left, size. */
	constexpr float Pixel = 1.f / 16.f;
	const TPair<FVector2D, FVector2D> Parts[] = {
		{FVector2D(-3.f, -1.f), FVector2D(6.f, 5.f)}, // body
		{FVector2D(-2.f, -4.f), FVector2D(1.f, 3.f)}, // shackle: left, right, top
		{FVector2D(1.f, -4.f), FVector2D(1.f, 3.f)},
		{FVector2D(-1.f, -5.f), FVector2D(2.f, 1.f)},
	};
}

bool SInventoryGrid::IsLockedCell(const FHhAxialCoord& Location) const
{
	const int32 Distance = UHhGridFunctions::GetHexDistance(Location, FHhAxialCoord(0, 0));
	return Distance > GridRadius && Distance <= ShownRadius;
}

int32 SInventoryGrid::PaintLocks(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, const int32 LayerId) const
{
	using namespace InventoryGridLockPaint;
	const FLinearColor Color = HudStyle::Color(EHudColor::TextDim).CopyWithNewOpacity(Opacity);
	const float Unit = FMath::Max(1.f, FMath::RoundToFloat(HexSize * Pixel));
	// The spiral goes from the centre outwards: the locked cells are its tail.
	for (int32 N = UHhGridFunctions::GetHexSpiralLength(GridRadius); N < NumCells; ++N)
	{
		const FVector2D Center = PowerGridOverlay::GetCellCenter(UHhGridFunctions::MakeHexAxialCoordFromSpiral(N), HexSize, Geometry.GetLocalSize());
		for (const TPair<FVector2D, FVector2D>& Part : Parts)
		{
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
				Geometry.ToPaintGeometry(Part.Value * Unit, FSlateLayoutTransform(Center + Part.Key * Unit)),
				FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, Color);
		}
	}
	return LayerId;
}
