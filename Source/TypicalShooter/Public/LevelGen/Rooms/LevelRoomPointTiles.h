// Cells of the point tiles placed apart from the cores (LevelGenerationRules B4a). Pure: the same layout and seed pick the
// same cells on every machine.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelPointTileParams;

namespace LevelRoomPointTiles
{
	/** Blocks enemies fight in: arenas, and corridors / normal rooms hosting a puzzle (its follow-up fights there). */
	TYPICALSHOOTER_API bool IsFightBlock(const FLevelRoomLayout& Layout, int32 Block);

	/** Cell of a fight block a spawn tile may stand on: no ramp, stairs, Taken (core) or reward cell. */
	TYPICALSHOOTER_API bool IsSpawnCell(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const TSet<FLevelCell>& Taken);

	/**
	 * Spawn tile cells of every fight block: max(MinSpawnPerArena, round(SpawnPerCell * cells)) of its cells that are no ramp,
	 * stairs, core (Taken) or reward cell, the farthest from the arena's door cells first (ties at random), as many as there are.
	 */
	TYPICALSHOOTER_API TArray<FLevelCell> PickSpawnCells(const FLevelRoomLayout& Layout, const TSet<FLevelCell>& Taken,
		const FLevelPointTileParams& Params, int32 Seed);

	/**
	 * Reward tile cells: the cell of every reward spot whose room (the block of its cell) is not in WithRewardPoints; none
	 * for bonus elevator rewards (their container appears in the cab).
	 */
	TYPICALSHOOTER_API TArray<FLevelCell> PickRewardCells(const FLevelRoomLayout& Layout, const TSet<int32>& WithRewardPoints);
}
