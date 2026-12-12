// Which prefab a piece of a layered level is spawned from (LevelRooms R20, LevelTiles R3).

#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"

#include "LevelGen/Rooms/LevelGrate.h"
#include "LevelGen/Rooms/LevelRailing.h"
#include "LevelGen/Rooms/LevelRoomsBiome.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTiles.h"

TSoftClassPtr<AActor> LevelRoomPiecePrefabs::GetBiomePrefab(const FLevelRoomsBiome& Set, const FLevelRoomPiece& Piece)
{
	switch (Piece.Kind)
	{
	case ELevelRoomPieceKind::Ramp: return Set.Ramp;
	case ELevelRoomPieceKind::Wall: return Set.Wall;
	case ELevelRoomPieceKind::Doorway: return Set.Doorway;
	case ELevelRoomPieceKind::Stripe: return Piece.Door == INDEX_NONE ? Set.Stripe : Set.DoorStripe;
	case ELevelRoomPieceKind::Chamfer: return Set.Chamfer;
	case ELevelRoomPieceKind::Railing:
		return Set.Railing.IsNull() ? TSoftClassPtr<AActor>(ALevelRailing::StaticClass()) : Set.Railing;
	case ELevelRoomPieceKind::Grate:
		return Set.Grate.IsNull() ? TSoftClassPtr<AActor>(ALevelGrate::StaticClass()) : Set.Grate;
	default: return Set.GetFloor(Piece.RoomKind);
	}
}

namespace LevelRoomPiecePrefabsTiles
{
	TSoftClassPtr<AActor> PickFromSet(const FLevelRoomsBiome& Set, const FLevelTileQuery& Query, const int32 Seed)
	{
		const ULevelTile* Tile = Set.TileSet ? LevelTiles::Pick(*Set.TileSet, Query, Seed) : nullptr;
		return Tile ? Tile->Prefab : TSoftClassPtr<AActor>();
	}
}

const ULevelTile* LevelRoomPiecePrefabs::PickTile(const FLevelRoomsBiome& Set, const ULevelTileSet* Override, const FLevelTileQuery& Query,
	const int32 Seed)
{
	const ULevelTile* Tile = Override ? LevelTiles::Pick(*Override, Query, Seed) : nullptr;
	return Tile ? Tile : (Set.TileSet ? LevelTiles::Pick(*Set.TileSet, Query, Seed) : nullptr);
}

TSoftClassPtr<AActor> LevelRoomPiecePrefabs::GetPrefab(const FLevelRoomsBiome& Set, const FLevelRoomPiece& Piece, const int32 Seed,
	const ULevelTileSet* Override)
{
	const ULevelTile* Tile = PickTile(Set, Override, LevelTiles::MakeQuery(Piece), Seed);
	return Tile && !Tile->Prefab.IsNull() ? Tile->Prefab : GetBiomePrefab(Set, Piece);
}

int32 LevelRoomPiecePrefabs::CountNichePrefabs(const FLevelRoomsBiome& Set)
{
	const bool bTiles = Set.TileSet && Set.TileSet->Tiles.ContainsByPredicate([](const ULevelTile* Tile)
	{
		return Tile && Tile->Role == ELevelTileRole::Niche && Tile->Weight > 0.f && !Tile->Prefab.IsNull();
	});
	return FMath::Max(Set.CorridorWallDecor.Num(), bTiles ? 1 : 0);
}

TSoftClassPtr<AActor> LevelRoomPiecePrefabs::GetNichePrefab(const FLevelRoomsBiome& Set, const FLevelRoomPiece& Chamfer,
	const int32 PrefabIndex, const int32 Seed)
{
	FLevelTileQuery Query = LevelTiles::MakeQuery(Chamfer);
	Query.Role = ELevelTileRole::Niche;
	const TSoftClassPtr<AActor> Tile = LevelRoomPiecePrefabsTiles::PickFromSet(Set, Query, Seed);
	if (!Tile.IsNull())
	{
		return Tile;
	}
	return Set.CorridorWallDecor.IsValidIndex(PrefabIndex) ? Set.CorridorWallDecor[PrefabIndex] : TSoftClassPtr<AActor>();
}
