// Which prefab a piece of a layered level is spawned from (LevelRooms R20, LevelTiles R3, BiomeSettings R7).

#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"

#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTiles.h"

TSoftClassPtr<ALevelTileActor> LevelRoomPiecePrefabs::PickTile(const ULevelTileSet* Set, const FLevelTileQuery& Query, const int32 Seed)
{
	return Set ? LevelTiles::Pick(*Set, Query, Seed) : TSoftClassPtr<ALevelTileActor>();
}

UClass* LevelRoomPiecePrefabs::PickActorClass(const ULevelRoomStyle* Style, const FLevelTileQuery& Query, const int32 Seed)
{
	UClass* Class = PickTile(LevelRoomStyles::GetTileSet(Style), Query, Seed).LoadSynchronous();
	return Class && Class->IsChildOf(LevelTiles::GetPrefabClass(Query.Role)) ? Class : nullptr;
}

TSoftClassPtr<ALevelTileActor> LevelRoomPiecePrefabs::GetPrefab(const ULevelTileSet* Set, const FLevelRoomPiece& Piece, const int32 Seed)
{
	// By role alone: a railing is a wall tile, a grate a floor tile; the prefab adapts to the variant in its context.
	return PickTile(Set, LevelTiles::MakeQuery(Piece), Seed);
}

