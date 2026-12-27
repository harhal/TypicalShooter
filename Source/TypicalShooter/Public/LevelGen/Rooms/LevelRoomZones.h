// The plan of a layered level: entrance, zones split by big arenas, main exit, small arenas (LevelRooms R3-R6, R9, R13, R16).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * Grows the plan: the entrance elevator on a random cell, then zone 0 from it, a big arena after the zone's corridor
	 * farthest from the entrance, zone 1 from that arena, ... and off the last zone's farthest corridors the boss arena, then the
	 * main exit elevator (while one does not fit, the zone grows one more block, a few times at most). A zone grows only from
	 * its own blocks, so every route to the boss arena and the main exit passes all big arenas in order.
	 * Then small arenas hang off random corridors (fewer if they do not fit) and dead end corridors are removed.
	 * Doors are Open (arena doors: Arena, main exit: Unlocked); false if the entrance, a zone, an arena or the exit did not fit.
	 */
	TYPICALSHOOTER_API bool BuildPlan(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);

	/** The finale's plan (RunBiomes R10): the entrance and the boss arena (BossArena R17) behind an arena door; false if it does not fit. */
	TYPICALSHOOTER_API bool BuildFinalePlan(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);

	/** Removes corridors linked to fewer than two blocks, repeatedly (R3). */
	TYPICALSHOOTER_API void PruneDeadEndCorridors(FLevelRoomLayout& Layout);
}
