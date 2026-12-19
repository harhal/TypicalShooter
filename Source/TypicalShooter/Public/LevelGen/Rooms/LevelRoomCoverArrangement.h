// How cover is arranged on an arena (LevelStructures D8): weights that favour chains of cover (pieces in neighbouring
// cells, pillars too), slabs facing the arena's middle, pillars away from the walls and slabs near its entrances.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelCoverParams;

/** One arena's shape for weighing slabs, in the cells' plane (hex circumradius 1). */
struct TYPICALSHOOTER_API FLevelCoverArenaFrame
{
	/** Centres of the arena's cells, relative to its first cell. */
	TMap<FLevelCell, FVector2D> Positions;
	FVector2D Middle = FVector2D::ZeroVector;
	/** Arena cells next to its door cells: the first step in from a door. */
	TSet<FLevelCell> Entrance;
};

namespace LevelCoverArrangement
{
	TYPICALSHOOTER_API FLevelCoverArenaFrame MakeFrame(const FLevelRoomLayout& Layout, int32 Arena);

	/**
	 * Weight of a cover spot: 1, plus ChainWeight if a cell of it shares a face with a cell of a piece in Placed (a chain,
	 * TileOccupancy R3a); a slab plus FacingMiddleWeight if it stands across the line to the arena's middle and
	 * EntranceWeight in an entrance cell; a corner plus FacingMiddleWeight with its point to the middle and EntranceWeight
	 * in an entrance cell; a pillar plus FacingMiddleWeight in a cell away from the walls (R3).
	 */
	TYPICALSHOOTER_API double GetWeight(const FLevelCoverArenaFrame& Frame, const FLevelCoverSpot& Spot,
		const TArray<FLevelCoverSpot>& Placed, const FLevelCoverParams& Params);
}
