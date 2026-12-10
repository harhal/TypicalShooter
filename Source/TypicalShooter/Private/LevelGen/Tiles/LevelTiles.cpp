// Which level tiles fit a piece (LevelTiles R1, R2).

#include "LevelGen/Tiles/LevelTiles.h"

ELevelTileRole LevelTiles::GetRole(const FLevelRoomPiece& Piece)
{
	switch (Piece.Kind)
	{
	case ELevelRoomPieceKind::Ramp: return ELevelTileRole::Ramp;
	case ELevelRoomPieceKind::Wall: return ELevelTileRole::Wall;
	case ELevelRoomPieceKind::Doorway: return ELevelTileRole::Doorway;
	case ELevelRoomPieceKind::Stripe: return Piece.Door == INDEX_NONE ? ELevelTileRole::Stripe : ELevelTileRole::DoorStripe;
	case ELevelRoomPieceKind::Chamfer: return ELevelTileRole::Chamfer;
	case ELevelRoomPieceKind::Railing: return ELevelTileRole::Railing;
	case ELevelRoomPieceKind::Grate: return ELevelTileRole::Grate;
	default: return ELevelTileRole::Floor;
	}
}

FLevelTileQuery LevelTiles::MakeQuery(const FLevelRoomPiece& Piece)
{
	FLevelTileQuery Query;
	Query.Role = GetRole(Piece);
	Query.RoomKind = Piece.RoomKind;
	Query.Layers = Piece.Layers;
	return Query;
}

bool LevelTiles::Matches(const ULevelTile& Tile, const FLevelTileQuery& Query)
{
	return Tile.Role == Query.Role
		&& (Tile.RoomKinds.IsEmpty() || Tile.RoomKinds.Contains(Query.RoomKind))
		&& (Tile.Layers == 0 || Tile.Layers == Query.Layers);
}
