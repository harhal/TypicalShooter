// Wall decor in the cut corners of corridors: which chamfers get a niche with a decor prefab (LevelStructures R1a).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

/** How the niches are rolled; sizes in cell units (hex circumradius 1). */
struct TYPICALSHOOTER_API FLevelCorridorDecorRoll
{
	float Share = 0.f;
	int32 PrefabCount = 0;
	double MinWidth = 0.0;
	double MaxWidth = 0.0;
	double MinDepth = 0.0;
	double MaxDepth = 0.0;
	/** Thickness of the niche's walls (around its gap and behind it). */
	double WallThickness = 0.0;
};

/** A chamfer piece that gets a niche with decor Prefab (index into the biome's list), sized in cell units. */
struct TYPICALSHOOTER_API FLevelCorridorDecorSlot
{
	int32 Piece = INDEX_NONE;
	int32 Prefab = INDEX_NONE;
	/** Width of the gap in the chamfer and depth of the niche behind it. */
	double Width = 0.0;
	double Depth = 0.0;
	/** Middle of the gap as a fraction of the chamfer (0 = Start). */
	double Center = 0.5;
};

namespace LevelCorridorDecor
{
	/**
	 * Decor slots among Pieces: one layer high chamfers (not stairs) at least GetMinLength long, each with chance Share,
	 * a random prefab, width and depth (D6), the gap where the cut corner is deepest; a slot whose niche with its walls
	 * does not fit behind the chamfer even at MinWidth / MinDepth is dropped. All from FRandomStream(hash of Seed), a
	 * fixed number of rolls per chamfer: the same everywhere.
	 */
	TYPICALSHOOTER_API TArray<FLevelCorridorDecorSlot> PickSlots(const TArray<FLevelRoomPiece>& Pieces, int32 Seed,
		const FLevelCorridorDecorRoll& Roll);

	/** Shortest chamfer that gets a niche: one and a half of the widest gap. */
	TYPICALSHOOTER_API double GetMinLength(const FLevelCorridorDecorRoll& Roll);

	/**
	 * How deep a box HalfWidth to each side of the point Center (fraction) of Chamfer reaches behind it (away from the
	 * walkable side) and stays inside the hex.
	 */
	TYPICALSHOOTER_API double GetNicheRoom(const FLevelChamfer& Chamfer, double HalfWidth, double Center = 0.5);

	/** The Center (fraction) with the most room for a box HalfWidth to each side, keeping it within the chamfer. */
	TYPICALSHOOTER_API double FindNicheCenter(const FLevelChamfer& Chamfer, double HalfWidth);

	/** The two parts of Chamfer around a gap of NicheWidth at Center (fraction; same direction, walkable side kept). */
	TYPICALSHOOTER_API TArray<FLevelChamfer> SplitAroundNiche(const FLevelChamfer& Chamfer, double NicheWidth, double Center);
}
