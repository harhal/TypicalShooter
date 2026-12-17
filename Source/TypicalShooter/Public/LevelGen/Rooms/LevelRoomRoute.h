// The way every player can always go: from the entrance through every big arena to the main exit (TileStates R26, R30).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

namespace LevelRooms
{
	/** The shortest such way over free doors, not through bypasses: blocks in walking order; empty if there is none. */
	TYPICALSHOOTER_API TArray<int32> FindMainRoute(const FLevelRoomLayout& Layout);
}
