// Puts a block of a ready shape into the plan (ArenaCores R1, R3, R4): the shape is the cells of a core, only its place, its
// turn and its door are looked for. Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelTileCell.h"

namespace LevelRooms
{
	/** What to attach: Cells of a core, all on one layer, as a block of Kind behind a door in State. */
	struct FLevelTemplateRequest
	{
		ELevelRoomKind Kind = ELevelRoomKind::BigArena;
		TArray<FLevelTileCell> Cells;
		int32 Zone = 0;
		ELevelDoorState Door = ELevelDoorState::Arena;
		/** The core's entry in the style's tile set, kept in the block. */
		int32 Entry = INDEX_NONE;
		/** Only where every cell right above is free too: room for a tall arena's air. */
		bool bNeedsLayerAbove = false;
	};

	/** Adds a block of Kind over Cells as Core places them; they have to be free. No door. Returns its id. */
	TYPICALSHOOTER_API int32 AddTemplateBlock(FLevelRoomLayout& Layout, ELevelRoomKind Kind, const TArray<FLevelTileCell>& Cells, int32 Zone,
		const FLevelBlockCore& Core);

	/**
	 * Adds a block of exactly the request's cells next to Anchor and joins them with a door on a cell one can walk. Every
	 * door spot of Anchor, every cell to enter by and every 60 degree turn is tried, in random order. The block remembers the
	 * cells that block the way: no door is put on them later either. Returns the new block id, or INDEX_NONE when the shape
	 * fits nowhere (the layout is then unchanged).
	 */
	TYPICALSHOOTER_API int32 AttachTemplate(FLevelRoomLayout& Layout, int32 Anchor, const FLevelTemplateRequest& Request, FRandomStream& Random);
}
