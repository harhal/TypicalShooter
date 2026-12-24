// Edits of a multi-cell tile's cells (room core, structure) for the core editor (CoreEditor R4): paint a cell with a role, erase it, mark the prefab's
// point cells. Every edit is one undoable transaction and notifies the property change (the window rebuilds).

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "LevelGen/Tiles/LevelTileCell.h"

class ALevelCellsTileActor;
struct FLevelRoomGeometry;

namespace LevelCoreCellsEdit
{
	/** The role of the core's cell at Offset; unset if the core has no such cell (no cells = the anchor alone, Solid). */
	TYPICALSHOOTEREDITOR_API TOptional<ELevelTileCellRole> GetRole(const ALevelCellsTileActor& Core, const FHhAxialCoord& Offset);

	/** Gives the cell at Offset Role, adding it (an empty core gets its Solid anchor first). False if it already had it. */
	TYPICALSHOOTEREDITOR_API bool Paint(ALevelCellsTileActor& Core, const FHhAxialCoord& Offset, ELevelTileCellRole Role);

	/** Removes the cell at Offset. False for the anchor (0, 0), which every core keeps, and for a cell it has not. */
	TYPICALSHOOTEREDITOR_API bool Erase(ALevelCellsTileActor& Core, const FHhAxialCoord& Offset);

	/**
	 * The cells under the prefab's spawn / reward points become SpawnPoint / RewardPoint: missing, Free and Walkable ones
	 * (a point on a Solid or Cover cell stands on the structure, e.g. an offer on a counter: kept). Returns the cells changed.
	 */
	TYPICALSHOOTEREDITOR_API int32 FillFromPrefab(ALevelCellsTileActor& Core, const FLevelRoomGeometry& Geometry);
}
