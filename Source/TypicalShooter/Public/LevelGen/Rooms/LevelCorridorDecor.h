// Wall decor in the cut corners of corridors: which chamfers get a niche with a decor prefab (LevelStructures R1a).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

/** A chamfer piece that gets a niche with decor Prefab (index into the biome's list). */
struct TYPICALSHOOTER_API FLevelCorridorDecorSlot
{
	int32 Piece = INDEX_NONE;
	int32 Prefab = INDEX_NONE;
};

namespace LevelCorridorDecor
{
	/**
	 * Decor slots among Pieces: one layer high chamfers (not stairs) at least MinLength long (hex circumradius 1), each
	 * with chance Share, a random one of PrefabCount prefabs; all from FRandomStream(hash of Seed), the same everywhere.
	 */
	TYPICALSHOOTER_API TArray<FLevelCorridorDecorSlot> PickSlots(const TArray<FLevelRoomPiece>& Pieces, int32 Seed, float Share,
		int32 PrefabCount, double MinLength);

	/** The two parts of Chamfer around a gap of NicheWidth in its middle (same direction, walkable side kept). */
	TYPICALSHOOTER_API TArray<FLevelChamfer> SplitAroundNiche(const FLevelChamfer& Chamfer, double NicheWidth);
}
