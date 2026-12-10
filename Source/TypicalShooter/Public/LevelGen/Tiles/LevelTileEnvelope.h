// The space a tile of a role may take, in its prefab's own frame (LevelTiles R5).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelTile.h"

namespace LevelTileEnvelope
{
	/**
	 * Box around the prefab's origin where the builder expects its geometry (placement as FLevelRoomsBiome's fields):
	 * floors / grates — the cell's hex, half a layer up and down; ramps — the cell, a layer up; walls / doorways /
	 * railings — the face, a layer high, a quarter tile thick; stripes — from the cell's centre to the face, flat; chamfers
	 * — 100 cm along Y, a layer high; niches — behind their gap (-X), a layer high. Each with a tenth of a tile to spare.
	 */
	TYPICALSHOOTER_API FBox Get(ELevelTileRole Role, const FLevelRoomGeometry& Geometry);
}
