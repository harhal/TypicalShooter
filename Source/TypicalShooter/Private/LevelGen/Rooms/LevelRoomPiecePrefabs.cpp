// Which prefab a piece of a layered level is spawned from (LevelRooms R20, LevelTiles R3, BiomeSettings R7).

#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"

#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTiles.h"

const ULevelTile* LevelRoomPiecePrefabs::PickTile(const ULevelTileSet* Set, const FLevelTileQuery& Query, const int32 Seed)
{
	return Set ? LevelTiles::Pick(*Set, Query, Seed) : nullptr;
}

UClass* LevelRoomPiecePrefabs::PickActorClass(const ULevelRoomStyle* Style, const FLevelTileQuery& Query, const int32 Seed)
{
	const ULevelTile* Tile = PickTile(LevelRoomStyles::GetTileSet(Style), Query, Seed);
	UClass* Class = Tile ? Tile->Prefab.LoadSynchronous() : nullptr;
	return Class && Class->IsChildOf(LevelTiles::GetPrefabClass(Query.Role)) ? Class : nullptr;
}

TSoftClassPtr<AActor> LevelRoomPiecePrefabs::GetPrefab(const ULevelTileSet* Set, const FLevelRoomPiece& Piece, const int32 Seed)
{
	// By role alone: a railing is a wall tile, a grate a floor tile; the prefab adapts to the variant in its context.
	const ULevelTile* Tile = PickTile(Set, LevelTiles::MakeQuery(Piece), Seed);
	return Tile ? Tile->Prefab : TSoftClassPtr<AActor>();
}

