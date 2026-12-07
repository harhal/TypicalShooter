// Searches over the block graph of a layered level: blocks are nodes, doors are edges (LevelRooms R15, R16).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

namespace LevelRoomGraph
{
	using FCanPass = TFunctionRef<bool(const FLevelDoor&)>;

	/** Any connecting door (everything but broken doors). */
	TYPICALSHOOTER_API bool AnyConnection(const FLevelDoor& Door);

	/** A door on the free route (R8): open, unlocked or an arena door. */
	TYPICALSHOOTER_API bool IsFreePassage(const FLevelDoor& Door);

	/** Steps (doors) from Start to every block reachable through doors CanPass lets through, never entering Excluded. */
	TYPICALSHOOTER_API TMap<int32, int32> FindDistances(const FLevelRoomLayout& Layout, int32 Start, FCanPass CanPass, int32 Excluded = INDEX_NONE);
}
