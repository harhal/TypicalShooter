// Which prefab a piece of a layered level is spawned from (LevelRooms R20, LevelTiles R3): a tile of its room style's set
// (BiomeSettings R7).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

struct FLevelTileQuery;
class ULevelRoomStyle;
class ALevelTileActor;
class ULevelTileSet;

namespace LevelRoomPiecePrefabs
{
	/** A tile for Query from Set (picked from Seed); null without a set or a fitting tile. */
	TYPICALSHOOTER_API TSoftClassPtr<ALevelTileActor> PickTile(const ULevelTileSet* Set, const FLevelTileQuery& Query, int32 Seed);

	/** Loaded tile of Query's role from Style's set (picked from Seed); null without one of LevelTiles::GetPrefabClass. */
	TYPICALSHOOTER_API UClass* PickActorClass(const ULevelRoomStyle* Style, const FLevelTileQuery& Query, int32 Seed);

	/** A tile of Set for the piece (picked from Seed); null without one: nothing stands in, the piece is left out (R13). */
	TYPICALSHOOTER_API TSoftClassPtr<ALevelTileActor> GetPrefab(const ULevelTileSet* Set, const FLevelRoomPiece& Piece, int32 Seed);
}
