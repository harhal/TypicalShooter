// Outline of a corridor cell: the walkable part is the convex hull of its open faces, the unused hex corners are cut off
// by chamfer walls, at most one corner each (LevelStructures R1, D4).

#pragma once

#include "CoreMinimal.h"

/** The two lengths a chamfer has (ChamferKinds R1): each kind has its own prefab, placed unscaled. */
enum class ELevelChamferKind : uint8
{
	/** The chord over one corner, from the corner's neighbour to its other neighbour. */
	Corner,
	/** Half a cut: from a neighbour of a run of two corners to the middle of the face between them. */
	Half,
};

/**
 * A chamfer wall inside a cell, in the cell's plane with the hex circumradius = 1 (X = yaw 0, Y = yaw 90). Walkable side
 * on the left of Start -> End; the corner it cuts off lies on the right.
 */
struct TYPICALSHOOTER_API FLevelChamfer
{
	FVector2D Start = FVector2D::ZeroVector;
	FVector2D End = FVector2D::ZeroVector;
	ELevelChamferKind Kind = ELevelChamferKind::Corner;
};

namespace LevelCorridorOutline
{
	/** The length of a chamfer of Kind with the hex circumradius = 1: all of the kind are as long (ChamferKinds R1). */
	TYPICALSHOOTER_API double GetLength(ELevelChamferKind Kind);

	/** Hex corner Index (circumradius 1) at yaw 60 * Index + 30: face F lies between corners F - 1 and F. */
	TYPICALSHOOTER_API FVector2D GetCorner(int32 Index);

	/**
	 * Chamfers of a corridor cell whose open faces (to the same corridor, with a door) are OpenMask (bit = face index).
	 * Unused corners (both faces closed) are cut off, at most one corner per chamfer (D4): a lone corner by the chord
	 * over it, two neighbours by two half cuts meeting in the middle of the face between them, longer runs by cutting
	 * their first and last corners (a dead end is a strip the whole length of the cell). None / all open: no chamfers.
	 */
	TYPICALSHOOTER_API TArray<FLevelChamfer> GetChamfers(int32 OpenMask);
}
