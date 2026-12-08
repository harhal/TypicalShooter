// Vertical links of a layered level (LevelStructures R11-R14).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * Makes TallRoomChance of the normal rooms and big arenas whose cells all have free cells above two layers high: those
	 * cells become their air. Own stream of the layout seed; after the plan is complete, so nothing is placed in the air.
	 */
	TYPICALSHOOTER_API void RaiseTallRooms(FLevelRoomLayout& Layout, float TallRoomChance);
}
