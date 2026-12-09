// Cover on the arenas of a layered level (LevelStructures R3, R4): pure placement over the layout.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelCoverParams;

namespace LevelRooms
{
	/**
	 * Puts cover on every arena, from its own stream of the layout seed (the plan does not depend on it): about
	 * PerCell pieces per cell, kinds by weight (a rolled kind without room gives way to the others), at least MinPerCell
	 * per cell where there is room (D7); slabs on faces between two arena cells, pillars at corners of three or in the
	 * middle of a cell. No cover touches a door cell, a reward, a mechanism or a puzzle trigger cell, at most MaxPerCell
	 * touch a cell, and the arena's cells stay joined through faces without a slab. The last step of Generate.
	 */
	TYPICALSHOOTER_API void PlaceCover(FLevelRoomLayout& Layout, const FLevelCoverParams& Params);

	/** Cells a cover piece touches: a slab's two, a corner pillar's three, a centred pillar's own. */
	TYPICALSHOOTER_API TArray<FLevelCell> GetCoverCells(const FLevelCoverSpot& Spot);

	/** Whether a slab stands on the face of Cell through Dir (listed from either side). */
	TYPICALSHOOTER_API bool HasSlab(const FLevelRoomLayout& Layout, const FLevelCell& Cell, ELevelCellDir Dir);
}
