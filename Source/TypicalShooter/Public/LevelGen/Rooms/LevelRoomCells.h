// Which cells of a block something is put on first.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

namespace LevelRoomCells
{
	/** The block's cells for rewards and mechanisms: inner cells first, cells at doors last, ties in random order; no ramps. */
	TArray<FLevelCell> Rank(const FLevelRoomLayout& Layout, int32 Block, FRandomStream& Random);

	/** The ranked cells without rewards and mechanisms on them. */
	TArray<FLevelCell> RankFree(const FLevelRoomLayout& Layout, int32 Block, FRandomStream& Random);
}
