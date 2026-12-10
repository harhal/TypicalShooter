// Which prefab a piece of a layered level is spawned from (LevelRooms R20, LevelTiles R3).

#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"

#include "LevelGen/Rooms/LevelGrate.h"
#include "LevelGen/Rooms/LevelRailing.h"
#include "LevelGen/Rooms/LevelRoomsBiome.h"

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
