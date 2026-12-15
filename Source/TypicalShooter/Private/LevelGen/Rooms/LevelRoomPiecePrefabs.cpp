// Which prefab a piece of a layered level is spawned from (LevelRooms R20, LevelTiles R3, BiomeSettings R7).

#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"

#include "LevelGen/GreyBox/LevelGreyEdge.h"
#include "LevelGen/GreyBox/LevelGreyTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTiles.h"

TSoftClassPtr<AActor> LevelRoomPiecePrefabs::GetDefaultPrefab(const FLevelRoomPiece& Piece)
{
	switch (Piece.Kind)
	{
	// Without a set: the grey wall / floor, which turn into a railing / a grate from the piece's variant.
	case ELevelRoomPieceKind::Railing: return TSoftClassPtr<AActor>(ALevelGreyEdge::StaticClass());
	case ELevelRoomPieceKind::Grate: return TSoftClassPtr<AActor>(ALevelGreyTile::StaticClass());
	default: return TSoftClassPtr<AActor>();
	}
}

const ULevelTile* LevelRoomPiecePrefabs::PickTile(const ULevelTileSet* Set, const FLevelTileQuery& Query, const int32 Seed)
{
	return Set ? LevelTiles::Pick(*Set, Query, Seed) : nullptr;
}

TSoftClassPtr<AActor> LevelRoomPiecePrefabs::GetPrefab(const ULevelTileSet* Set, const FLevelRoomPiece& Piece, const int32 Seed)
{
	if (!Set)
	{
		return GetDefaultPrefab(Piece);
	}
	// By role alone: a railing is a wall tile, a grate a floor tile; the prefab adapts to the variant in its context.
	const ULevelTile* Tile = PickTile(Set, LevelTiles::MakeQuery(Piece), Seed);
	return Tile && !Tile->Prefab.IsNull() ? Tile->Prefab : GetDefaultPrefab(Piece);
}

