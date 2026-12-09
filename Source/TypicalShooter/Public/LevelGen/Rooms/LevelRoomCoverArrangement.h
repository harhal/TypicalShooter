// How slabs are arranged on an arena (LevelStructures D8): weights that favour chains of slabs, slabs facing the
// arena's middle and slabs near its entrances.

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
	 * Weight of a slab spot: 1, plus ChainWeight if it shares an end with a slab in Placed, plus FacingMiddleWeight if it
	 * stands across the line to the arena's middle (cover from the middle), plus EntranceWeight if it touches an entrance
	 * cell.
	 */
	TYPICALSHOOTER_API double GetSlabWeight(const FLevelCoverArenaFrame& Frame, const FLevelCoverSpot& Slab,
		const TArray<FLevelCoverSpot>& Placed, const FLevelCoverParams& Params);
}
