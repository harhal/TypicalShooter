// Outline of a corridor cell: the walkable part is the convex hull of its open faces, the unused hex corners are cut off
// by chamfer walls (LevelStructures R1).

#pragma once

#include "CoreMinimal.h"

/**
 * A chamfer wall inside a cell, in the cell's plane with the hex circumradius = 1 (X = yaw 0, Y = yaw 90). Walkable side
 * on the left of Start -> End; the corner it cuts off lies on the right.
 */
struct TYPICALSHOOTER_API FLevelChamfer
{
	FVector2D Start = FVector2D::ZeroVector;
	FVector2D End = FVector2D::ZeroVector;
};

namespace LevelCorridorOutline
{
	/** Hex corner Index (circumradius 1) at yaw 60 * Index + 30: face F lies between corners F - 1 and F. */
	TYPICALSHOOTER_API FVector2D GetCorner(int32 Index);

	/**
	 * Chamfers of a corridor cell whose open faces (to the same corridor, with a door) are OpenMask (bit = face index).
	 * Two or more open faces: every edge of the hull of their corners that is not a hex side. One open face: a strip from
	 * it to the centre (three walls). None / all open: no chamfers.
	 */
	TYPICALSHOOTER_API TArray<FLevelChamfer> GetChamfers(int32 OpenMask);
}
