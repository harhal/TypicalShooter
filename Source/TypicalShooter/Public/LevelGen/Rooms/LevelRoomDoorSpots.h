// Where a new block may be joined to a block of the plan: its faces with free cells behind them. Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

/** A door from Cell of the block through its face (floor, ceiling) Dir into a free cell. */
struct FLevelDoorSpot
{
	FLevelCell Cell;
	ELevelCellDir Dir = ELevelCellDir::Right;
};

namespace LevelRooms
{
	/** The door spots of Anchor in random order: none on stairs, ramps or cells that block the way. OnlyFace / OnlyLayer limit
	 *  them to that face / to its cells of that layer. */
	TYPICALSHOOTER_API TArray<FLevelDoorSpot> FindDoorSpots(const FLevelRoomLayout& Layout, int32 Anchor, ELevelAttachDirs Dirs, FRandomStream& Random,
		int32 OnlyFace = INDEX_NONE, int32 OnlyLayer = INDEX_NONE);
}
