// How far a level's cells are from a place on foot: through the doors anybody opens by coming near, over stairs and ramps.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

namespace LevelRoomWalk
{
	/** Steps from cell to cell from the nearest of From, by cell; those nobody can walk to are not in it. */
	TYPICALSHOOTER_API TMap<FLevelCell, int32> GetSteps(const FLevelRoomLayout& Layout, const TArray<FLevelCell>& From);
}
