// What stands between the player and the branches of a working level: sources of power for its doors, rewards and elevators
// (TileStates R27-R29, R33). Pure steps over the layout, after the main route is known.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * Step 3 (R27): sources by the shares of Params.Power. Branches (bypasses, rewards above an arena's base one) get a
	 * mechanism with its element inside or a puzzle (Params.Puzzles, at most one button puzzle per block) in the block the
	 * player comes from; the puzzle sets its reward's quality before the way is known. A powered bypass is a Mechanism door.
	 * Plain doors of the main route get only mechanisms with an element, standing behind the door, and stay open.
	 */
	TYPICALSHOOTER_API void PlacePower(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);

	/** Step 4 (R28): EmptyShare of the branches' mechanisms lose their element; it appears nowhere else. */
	TYPICALSHOOTER_API void RemoveElements(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);

	/** Step 5 (R29): UnpoweredShare of the branches' mechanisms get a puzzle beside them as their power (PoweredBy). */
	TYPICALSHOOTER_API void UnpowerMechanisms(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);
}
