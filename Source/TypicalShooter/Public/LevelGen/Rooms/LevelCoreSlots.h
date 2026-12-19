// The cells a room core's slots stand on (CoreEditor R3a): computed from where each slot is in the prefab, so the puzzle
// slot planner sees them on their own cells, not all on the anchor. Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelCell.h"
#include "LevelGen/Tiles/LevelSlots.h"

struct FLevelRoomGeometry;

/** The slots of a core that stand over one level cell. */
struct TYPICALSHOOTER_API FLevelCoreSlotCell
{
	FLevelCell Cell;
	/** In the prefab's frame, as LevelSlots::Collect gives them. */
	TArray<FLevelTileSlot> Slots;
};

namespace LevelCoreSlots
{
	/** The level cell a slot of a core at Anchor turned by Rotation steps stands over (LevelCoreFootprint::FindOffset, rotated). */
	TYPICALSHOOTER_API FLevelCell GetCell(const FLevelTileSlot& Slot, const FLevelCell& Anchor, int32 Rotation, const FLevelRoomGeometry& Geometry);

	/** Slots grouped by their cells, in the order the cells first appear. */
	TYPICALSHOOTER_API TArray<FLevelCoreSlotCell> GroupByCell(const TArray<FLevelTileSlot>& Slots, const FLevelCell& Anchor, int32 Rotation,
		const FLevelRoomGeometry& Geometry);
}
