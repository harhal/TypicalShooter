// Doors beyond the plan's tree: loops, ways around arenas behind mechanisms, broken doors, door states (LevelRooms R7, R8, R17).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * After BuildPlan: adds loop doors between touching corridors / normal rooms of one zone (LoopChance), makes UnlockedShare
	 * of the plain free doors Unlocked, adds up to BypassCount Mechanism doors between touching corridors / normal rooms of
	 * different zones with a mechanism on the lower zone's side (its resource is the player's own), then broken doors on BrokenDoorShare of the remaining touching unlinked pairs,
	 * pairs with an arena first. Run before blocks are removed: mechanisms keep door indices.
	 */
	TYPICALSHOOTER_API void AssignDoors(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);
}
