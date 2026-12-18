// Cells of the point tiles placed apart from the cores (LevelGenerationRules B4a). Pure: the same layout and seed pick the
// same cells on every machine.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelCellOccupancy;

/** A reward point tile: the layout reward it gives out and the cell it stands on. */
struct TYPICALSHOOTER_API FLevelRewardTile
{
	/** Index into FLevelRoomLayout::Rewards. */
	int32 Reward = INDEX_NONE;
	FLevelCell Cell;

	bool operator==(const FLevelRewardTile& Other) const { return Reward == Other.Reward && Cell == Other.Cell; }
};

namespace LevelRoomPointTiles
{
	/** Blocks enemies fight in: the arenas (corridors have no encounter, their puzzles no follow-up fight). */
	TYPICALSHOOTER_API bool IsFightBlock(const FLevelRoomLayout& Layout, int32 Block);

	/** Cell of a fight block a spawn tile may stand on: no ramp, stairs, Taken (core) or reward cell. */
	TYPICALSHOOTER_API bool IsSpawnCell(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const TSet<FLevelCell>& Taken);

	/**
	 * Spawn tile cells of every fight block: Counts[block] (TileOccupancy R4a: from its arena style; none listed = none) of its cells that are no ramp,
	 * stairs, core (Taken) or reward cell, the farthest from the arena's door cells first (ties at random), as many as there are.
	 */
	TYPICALSHOOTER_API TArray<FLevelCell> PickSpawnCells(const FLevelRoomLayout& Layout, const TSet<FLevelCell>& Taken,
		const TMap<int32, int32>& Counts, int32 Seed);

	/**
	 * Reward point tiles (TileOccupancy R4): one for every reward spot but bonus elevators' (their container appears in the
	 * cab) and the first ones of a room whose core has reward points (CorePoints: block -> count). A tile takes its reward's
	 * cell in Occupancy, else (taken by a core) the nearest free cell of the same block (ties in block order) once every
	 * reward has tried its own; none when the block has no free cell left.
	 */
	TYPICALSHOOTER_API TArray<FLevelRewardTile> PlaceRewardTiles(const FLevelRoomLayout& Layout, const TMap<int32, int32>& CorePoints,
		FLevelCellOccupancy& Occupancy);
}
