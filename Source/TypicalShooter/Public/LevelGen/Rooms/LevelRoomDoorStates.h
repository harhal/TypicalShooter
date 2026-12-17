// Doors beyond the plan's tree: loops, ways around arenas, broken doors (LevelRooms R7, R8, R17).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * Adds loop doors between touching corridors / normal rooms of one zone (LoopChance), makes UnlockedShare of the plain
	 * free doors Unlocked, then adds up to BypassCount bypasses: open ways (bBypass) between touching corridors / normal
	 * rooms of different zones, the door's cell on the lower zone's side.
	 */
	TYPICALSHOOTER_API void AddPassages(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);

	/** Broken doors on BrokenDoorShare of the touching unlinked pairs, pairs with an arena first (TileStates R32). */
	TYPICALSHOOTER_API void AddBrokenDoors(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);
}
