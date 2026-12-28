// Puts a block of a ready shape into the plan (ArenaCores R1): the cells of a core. Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelTileCell.h"

namespace LevelRooms
{
	/** Adds a block of Kind over Cells as Core places them; they have to be free. The block remembers the cells that block the
	 *  way: no door is put on them later. No door yet. Returns its id. */
	TYPICALSHOOTER_API int32 AddTemplateBlock(FLevelRoomLayout& Layout, ELevelRoomKind Kind, const TArray<FLevelTileCell>& Cells, int32 Zone,
		const FLevelBlockCore& Core);
}
