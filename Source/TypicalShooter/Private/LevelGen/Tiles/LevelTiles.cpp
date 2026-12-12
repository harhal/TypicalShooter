// Which level tiles fit a piece (LevelTiles R1, R2).

#include "LevelGen/Tiles/LevelTiles.h"

#include "LevelGen/Tiles/LevelTileSet.h"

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

namespace LevelTilesPick
{
	int32 CountFilters(const ULevelTile& Tile)
	{
		return (Tile.RoomKinds.IsEmpty() ? 0 : 1) + (Tile.Layers == 0 ? 0 : 1);
	}

	/** Matching tiles with a weight and the most filters. */
	TArray<const ULevelTile*> FindCandidates(const ULevelTileSet& Set, const FLevelTileQuery& Query)
	{
		TArray<const ULevelTile*> Candidates;
		int32 MostFilters = 0;
		for (const ULevelTile* Tile : Set.Tiles)
		{
			if (!Tile || Tile->Weight <= 0.f || !LevelTiles::Matches(*Tile, Query))
			{
				continue;
			}
			const int32 Filters = CountFilters(*Tile);
			if (Filters > MostFilters)
			{
				MostFilters = Filters;
				Candidates.Reset();
			}
			if (Filters == MostFilters)
			{
				Candidates.Add(Tile);
			}
		}
		return Candidates;
	}
}

int32 LevelTiles::MakePieceSeed(const int32 LevelSeed, const int32 PieceIndex)
{
	return static_cast<int32>(HashCombine(::GetTypeHash(LevelSeed), ::GetTypeHash(PieceIndex)));
}

const ULevelTile* LevelTiles::Pick(const ULevelTileSet& Set, const FLevelTileQuery& Query, const int32 Seed)
{
	const TArray<const ULevelTile*> Candidates = LevelTilesPick::FindCandidates(Set, Query);
	float Total = 0.f;
	for (const ULevelTile* Tile : Candidates)
	{
		Total += Tile->Weight;
	}
	// Mixed so that neighbouring seeds (piece indices) do not roll neighbouring numbers.
	float Roll = FRandomStream(static_cast<int32>(FCrc::MemCrc32(&Seed, sizeof(Seed)))).FRand() * Total;
	for (const ULevelTile* Tile : Candidates)
	{
		Roll -= Tile->Weight;
		if (Roll < 0.f)
		{
			return Tile;
		}
	}
	return Candidates.IsEmpty() ? nullptr : Candidates.Last();
}
