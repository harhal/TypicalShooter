// The space a tile of a role may take, in its prefab's own frame (LevelTiles R5).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelTileRole.h"

class ALevelCoreTileActor;
class ALevelTileActor;

namespace LevelTileEnvelope
{

	/**
	 * Box around the prefab's origin where the builder expects its geometry: floors / grates — the cell's hex, half a
	 * layer up and down; ramps (Elevator) — the cell, a layer up; walls / doorways / railings — the face, a layer high, a
	 * quarter tile thick; chamfers — 100 cm along Y, a layer high; cover — the face; pillars — half a tile square, two
	 * layers high; spawn / reward points — the cell's floor up to a layer; exits — the cell from half a layer down to a
	 * layer up. Each with a tenth of a tile to spare.
	 */
	TYPICALSHOOTER_API FBox Get(ELevelTileRole Role, const FLevelRoomGeometry& Geometry);

	/** A core's space: the floor boxes of its footprint's cells (unturned) from below the floor up to a layer, with the spare. */
	TYPICALSHOOTER_API FBox GetCore(const ALevelCoreTileActor& Core, const FLevelRoomGeometry& Geometry);

	/** GetCore for a core tile, else Get. */
	TYPICALSHOOTER_API FBox GetFor(const ALevelTileActor& Tile, const FLevelRoomGeometry& Geometry);
}
