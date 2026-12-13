// Cells of the point tiles placed apart from the cores (LevelGenerationRules B4a). Pure: the same layout and seed pick the
// same cells on every machine.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelPointTileParams;

namespace LevelRoomPointTiles
{
	/**
	 * Spawn tile cells of every arena: max(MinSpawnPerArena, round(SpawnPerCell * cells)) of its cells that are no ramp,
	 * stairs, core (Taken) or reward cell, the farthest from the arena's door cells first (ties at random), as many as there are.
	 */
	TYPICALSHOOTER_API TArray<FLevelCell> PickSpawnCells(const FLevelRoomLayout& Layout, const TSet<FLevelCell>& Taken,
		const FLevelPointTileParams& Params, int32 Seed);

	/** Reward tile cells: the cell of every reward spot whose room (the block of its cell) is not in WithRewardPoints. */
	TYPICALSHOOTER_API TArray<FLevelCell> PickRewardCells(const FLevelRoomLayout& Layout, const TSet<int32>& WithRewardPoints);
}
