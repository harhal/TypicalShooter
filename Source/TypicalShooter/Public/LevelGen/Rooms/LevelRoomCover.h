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
	 * rolled kind without room gives way to the others). Every piece stands inside one free cell (TileOccupancy R3, R8):
	 * a slab from corner to opposite corner through its middle, a corner of two walls from its middle, a pillar; no
	 * cover on a door cell, a reward, a mechanism or a ramp, and every side of every wall stays reachable over the
	 * arena (R8). The last tiles of a level: the builder calls it after the cores and point tiles.
	 */
	TYPICALSHOOTER_API void PlaceCover(FLevelRoomLayout& Layout, const FLevelCoverParams& Params, FLevelCellOccupancy& Occupancy);

	/** PlaceCover over the layout's structure alone (LevelCellOccupancy::ClaimStructure). */
	TYPICALSHOOTER_API void PlaceCover(FLevelRoomLayout& Layout, const FLevelCoverParams& Params);

	/** Cells cover keeps clear of: both cells of a door (bDoors), rewards, mechanisms, both ends of a ramp. */
	TYPICALSHOOTER_API TSet<FLevelCell> GetCellsKeptClear(const FLevelRoomLayout& Layout, bool bDoors = true);

	/** Cells a cover piece takes: its own (TileOccupancy R3). */
	TYPICALSHOOTER_API TArray<FLevelCell> GetCoverCells(const FLevelCoverSpot& Spot);

	/**
	 * Corners of its cell (LevelCorridorOutline::GetCorner) the walls of Spot run to from the cell's middle (TileOccupancy
	 * R8), ascending: a slab's Dir and Dir + 3, a corner's Dir - 1 and Dir + 1, none for a pillar.
	 */
	TYPICALSHOOTER_API TArray<int32> GetCoverWallCorners(const FLevelCoverSpot& Spot);

	/** The face the slab of Spot turns its flat side to: a quarter turn from its corner. */
	TYPICALSHOOTER_API ELevelCellDir GetSlabFace(const FLevelCoverSpot& Spot);

	/** How many parts the walls of Spot cut its cell into: 2 for a slab or a corner, 1 for a pillar. */
	TYPICALSHOOTER_API int32 GetCoverSideCount(const FLevelCoverSpot& Spot);

	/** The part of Spot's cell face Face opens on (0 .. GetCoverSideCount - 1): faces of one part are joined inside the cell. */
	TYPICALSHOOTER_API int32 GetCoverSide(const FLevelCoverSpot& Spot, int32 Face);

	/**
	 * Whether every part of every cell of Arena (cut by its cover's walls) is reached from the others through faces;
	 * Blocked cells (a core's Solid / Cover cells, CoreEditor R2) are walked neither through nor to.
	 */
	TYPICALSHOOTER_API bool IsArenaWalkable(const FLevelRoomLayout& Layout, int32 Arena, const TSet<FLevelCell>& Blocked = TSet<FLevelCell>());
}
