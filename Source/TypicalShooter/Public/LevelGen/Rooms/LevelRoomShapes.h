// Shapes of level blocks grown in free cells: compact rooms and corridor chains (LevelRooms R3, R5).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelCell.h"

namespace LevelRoomShapes
{
	using FIsFree = TFunctionRef<bool(const FLevelCell&)>;

	/**
	 * A compact room of up to TargetSize cells on Seed's layer, grown from Seed through free cells (each next cell is the
	 * free neighbour touching most room cells). With bFatCore the room starts as a radius 1 hex (7 cells) that contains
	 * Seed; empty if no such hex fits. Seed must be free. Fewer cells than TargetSize when the free space runs out.
	 */
	TYPICALSHOOTER_API TArray<FLevelCell> GrowRoom(const FLevelCell& Seed, int32 TargetSize, bool bFatCore, FIsFree IsFree, FRandomStream& Random);

	/**
	 * A corridor chain of up to TargetLength cells on Seed's layer, starting at Seed: each next cell touches the last one
	 * and no other chain cell; it keeps going straight with StraightChance. Shorter when the chain gets stuck.
	 * FirstDir (a face index) forces the first step; the chain stays one cell long if that cell is not free.
	 */
	TYPICALSHOOTER_API TArray<FLevelCell> GrowCorridor(const FLevelCell& Seed, int32 TargetLength, FIsFree IsFree, FRandomStream& Random,
		float StraightChance = 0.6f, int32 FirstDir = INDEX_NONE);

	/** Cells form a chain: one layer, connected, every cell touches at most two others (no forks, no triangles). */
	TYPICALSHOOTER_API bool IsChain(const TArray<FLevelCell>& Cells);

	/** Cells are connected through faces of one layer. */
	TYPICALSHOOTER_API bool IsConnected(const TArray<FLevelCell>& Cells);

	/** Cells stand one above another on one hex, every layer from the lowest to the highest once (a shaft). */
	TYPICALSHOOTER_API bool IsColumn(const TArray<FLevelCell>& Cells);

	/** Some cell of Cells has all six face neighbours inside Cells. */
	TYPICALSHOOTER_API bool HasFatCore(const TArray<FLevelCell>& Cells);
}
