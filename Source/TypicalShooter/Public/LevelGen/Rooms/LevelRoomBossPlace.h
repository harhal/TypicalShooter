// Puts the boss arena into the plan before anything else but the entrance (ArenaCores R13): as far from it as the arena fits,
// the level is then built between the two. Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/** How far Cells are from the entrance shaft: the nearest of them, in hexes, whatever the layer. */
	TYPICALSHOOTER_API int32 GetDistanceToEntrance(const FLevelRoomLayout& Layout, const TArray<FLevelCell>& Cells);

	/**
	 * Adds the boss arena at one of the places farthest from the entrance, picked by Random: the shape of the first core of its
	 * style that fits, or a grown room while the style has no cores. A tall or two layer style takes the layer above at once,
	 * where there is one. It has no door yet (LayCorridorTo). Returns the block id or INDEX_NONE.
	 */
	TYPICALSHOOTER_API int32 PlaceBossArena(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);
}
