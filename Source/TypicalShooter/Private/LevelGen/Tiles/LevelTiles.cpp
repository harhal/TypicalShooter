// Which level tiles fit a piece (LevelTiles R1, R2).

#include "LevelGen/Tiles/LevelTiles.h"

#include "ItemsContainer.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelLift.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Shop/LevelShopOffer.h"

UClass* LevelTiles::GetPrefabClass(const ELevelTileRole Role)
{
	switch (Role)
	{
	case ELevelTileRole::Cover:
	case ELevelTileRole::Pillar: return ALevelCover::StaticClass();
	case ELevelTileRole::Exit: return ALevelExit::StaticClass();
	case ELevelTileRole::Door: return ALevelDoor::StaticClass();
	case ELevelTileRole::Lift: return ALevelLift::StaticClass();
	case ELevelTileRole::ElevatorCab: return ALevelElevatorCab::StaticClass();
	case ELevelTileRole::PuzzleTarget: return AArenaTargetTrigger::StaticClass();
	case ELevelTileRole::PuzzleDestructible: return AArenaDestructibleTrigger::StaticClass();
	case ELevelTileRole::PuzzleButton: return AArenaButtonTrigger::StaticClass();
	case ELevelTileRole::PuzzleLamps: return AArenaPuzzle::StaticClass();
	case ELevelTileRole::Mechanism: return ALevelMechanism::StaticClass();
	case ELevelTileRole::ShopOffer: return ALevelShopOffer::StaticClass();
	case ELevelTileRole::Container: return AItemsContainer::StaticClass();
	default: return ALevelTilePrefabActor::StaticClass();
	}
}

ELevelTileRole LevelTiles::GetRole(const FLevelRoomPiece& Piece)
{
	switch (Piece.Kind)
	{
	case ELevelRoomPieceKind::Ramp: return ELevelTileRole::Elevator;
	case ELevelRoomPieceKind::Wall: return ELevelTileRole::Wall;
	case ELevelRoomPieceKind::Doorway: return ELevelTileRole::Doorway;
	case ELevelRoomPieceKind::Chamfer: return ELevelTileRole::Chamfer;
	case ELevelRoomPieceKind::Railing: return ELevelTileRole::Wall;
	case ELevelRoomPieceKind::Grate: return ELevelTileRole::Floor;
	default: return ELevelTileRole::Floor;
	}
}

ELevelTileVariant LevelTiles::GetVariant(const FLevelRoomPiece& Piece)
{
	switch (Piece.Kind)
	{
	case ELevelRoomPieceKind::Railing: return ELevelTileVariant::Overlook;
	case ELevelRoomPieceKind::Grate: return ELevelTileVariant::Grate;
	default: return ELevelTileVariant::Default;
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
	return Tile.Role == Query.Role;
}

namespace LevelTilesPick
{
	struct FCandidate
	{
		const ULevelTile* Tile = nullptr;
		float Weight = 0.f;
	};

	/** Matching tiles with their tile-set entry weight. */
	TArray<FCandidate> FindCandidates(const ULevelTileSet& Set, const FLevelTileQuery& Query)
	{
		TArray<FCandidate> Candidates;
		const FLevelTileSetRole* Role = Set.Roles.FindByPredicate([&Query](const FLevelTileSetRole& Candidate) { return Candidate.Role == Query.Role; });
		if (Role)
		{
			for (const FLevelTileSetEntry& Entry : Role->Entries)
			{
				if (Entry.Tile && Entry.Weight > 0.f)
				{
					Candidates.Add({Entry.Tile, Entry.Weight});
				}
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
	const TArray<LevelTilesPick::FCandidate> Candidates = LevelTilesPick::FindCandidates(Set, Query);
	float Total = 0.f;
	for (const LevelTilesPick::FCandidate& Candidate : Candidates)
	{
		Total += Candidate.Weight;
	}
	// Mixed so that neighbouring seeds (piece indices) do not roll neighbouring numbers.
	float Roll = FRandomStream(static_cast<int32>(FCrc::MemCrc32(&Seed, sizeof(Seed)))).FRand() * Total;
	for (const LevelTilesPick::FCandidate& Candidate : Candidates)
	{
		Roll -= Candidate.Weight;
		if (Roll < 0.f)
		{
			return Candidate.Tile;
		}
	}
	return Candidates.IsEmpty() ? nullptr : Candidates.Last().Tile;
}
