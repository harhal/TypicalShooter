// Cover on the arenas of a layered level (LevelStructures R3, R4): pure placement over the layout.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelCellOccupancy;
struct FLevelCoverParams;

namespace LevelRooms
{
	/**
	 * Puts cover on every arena, from its own stream of the layout seed (the plan does not depend on it): pieces until
	 * they take about PerCell of the arena's cells, at least MinPerCell where there is room (D7), kinds by weight (a
	 * rolled kind without room gives way to the others); slabs on faces between two arena cells, pillars in the middle
	 * of a cell. A piece takes every cell it touches in Occupancy and stands only on free ones (TileOccupancy R3: no
	 * other tile, no other cover); no cover touches a door cell, a reward, or a mechanism, and the arena's cells stay
	 * joined through faces without a slab. The last tiles of a level: the builder calls it after the cores and point tiles.
	 */
	TYPICALSHOOTER_API void PlaceCover(FLevelRoomLayout& Layout, const FLevelCoverParams& Params, FLevelCellOccupancy& Occupancy);

	/** PlaceCover over the layout's structure alone (LevelCellOccupancy::ClaimStructure). */
	TYPICALSHOOTER_API void PlaceCover(FLevelRoomLayout& Layout, const FLevelCoverParams& Params);

	/** Cells a cover piece touches: a slab's two, a corner pillar's three, a centred pillar's own. */
	TYPICALSHOOTER_API TArray<FLevelCell> GetCoverCells(const FLevelCoverSpot& Spot);

	/** Whether a slab stands on the face of Cell through Dir (listed from either side). */
	TYPICALSHOOTER_API bool HasSlab(const FLevelRoomLayout& Layout, const FLevelCell& Cell, ELevelCellDir Dir);
}
