// Which prefab a piece of a layered level is spawned from (LevelRooms R20, LevelTiles R3): a tile of its room style's set
// (BiomeSettings R7).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

struct FLevelTileQuery;
class ULevelTile;
class ULevelTileSet;

namespace LevelRoomPiecePrefabs
{
	/** Without a tile: railings / grates stand as the grey classes, other pieces are left out. */
	TYPICALSHOOTER_API TSoftClassPtr<AActor> GetDefaultPrefab(const FLevelRoomPiece& Piece);

	/** A tile for Query from Set (picked from Seed); null without a set or a fitting tile. */
	TYPICALSHOOTER_API const ULevelTile* PickTile(const ULevelTileSet* Set, const FLevelTileQuery& Query, int32 Seed);

	/** A tile of Set for the piece (picked from Seed), else GetDefaultPrefab. */
	TYPICALSHOOTER_API TSoftClassPtr<AActor> GetPrefab(const ULevelTileSet* Set, const FLevelRoomPiece& Piece, int32 Seed);

	/** The niche in Chamfer's slot: a niche tile of Set (picked from Seed); null if it has none. */
}
