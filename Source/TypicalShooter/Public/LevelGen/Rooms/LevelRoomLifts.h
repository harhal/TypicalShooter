// Lifts as an alternative to stair ramps between layers (LevelStructures R2a).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

namespace LevelRooms
{
	/**
	 * Marks each stairs (a door up / down) as a lift with chance Share, from its own stream of the layout seed: the plan
	 * and every other roll stay the same whatever the share.
	 */
	TYPICALSHOOTER_API void AssignLifts(FLevelRoomLayout& Layout, float Share);
}
