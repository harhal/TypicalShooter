// Size of the inventory grid's hexes (InventoryUI R-S2): the whole grid inscribed in the space it is given. Pointy-top
// hexes, HexSize = centre to corner (as in HarhalHexagonalGrid).

#pragma once

#include "CoreMinimal.h"

namespace InventoryGridFit
{
	/** Width and height of a hex-shaped grid of Radius. */
	TYPICALSHOOTER_API FVector2D GetGridSize(int32 Radius, float HexSize);

	/** The biggest hex size the grid fits Available with, whole units, at most MaxHexSize (0 = no limit), at least 1. */
	TYPICALSHOOTER_API float GetHexSize(int32 Radius, const FVector2D& Available, float MaxHexSize = 0.f);
}
