// SInventoryGrid: the padlocks of the cells waiting for a capacity upgrade (InventoryUI R-S2).

#include "UI/Slate/InventoryGrid.h"

#include "HhGridFunctions.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UI/InventoryUISettings.h"
#include "UI/Slate/PowerGridOverlay.h"
#include "UI/Style/HudStyle.h"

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
		const FVector2D Center = PowerGridOverlay::GetCellCenter(Location, HexSize, Geometry.GetLocalSize());
		for (const FBox2D& Part : Settings.LockParts)
		{
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
				Geometry.ToPaintGeometry(Part.GetSize() * Unit, FSlateLayoutTransform(Center + Part.Min * Unit)),
				HudStyle::WhiteBrush(), ESlateDrawEffect::None, Color);
		}
	}
	return LayerId;
}
