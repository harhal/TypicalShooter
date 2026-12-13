// The space a tile of a role may take, in its prefab's own frame (LevelTiles R5).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelTile.h"

class ULevelCoreTile;

namespace LevelTileEnvelope
{
	/** Decor stands this share of the way from its cell's centre to the wall, facing the wall (+X). */
	constexpr float DecorWallShare = 0.7f;

	/**
	 * Box around the prefab's origin where the builder expects its geometry (placement as FLevelRoomsBiome's fields):
	 * floors / grates — the cell's hex, half a layer up and down; ramps — the cell, a layer up; walls / doorways /
	 * railings — the face, a layer high, a quarter tile thick; stripes — from the cell's centre to the face, flat; chamfers
	 * — 100 cm along Y, a layer high; niches — behind their gap (-X), a layer high; decor — from halfway to the cell's centre
	 * up to the wall, a face wide, a layer high; pillars — half a tile square, two layers high; wall niches — as walls.
	 * Each with a tenth of a tile to spare.
	 */
	TYPICALSHOOTER_API FBox Get(ELevelTileRole Role, const FLevelRoomGeometry& Geometry);

	/** A core's space: the floor boxes of its footprint's cells (unturned) from below the floor up to a layer, with the spare. */
	TYPICALSHOOTER_API FBox GetCore(const ULevelCoreTile& Core, const FLevelRoomGeometry& Geometry);

	/** GetCore for a core tile, else Get. */
	TYPICALSHOOTER_API FBox GetFor(const ULevelTile& Tile, const FLevelRoomGeometry& Geometry);
}
