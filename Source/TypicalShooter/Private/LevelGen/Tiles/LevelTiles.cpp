// Which level tiles fit a piece (LevelTiles R1, R2).

#include "LevelGen/Tiles/LevelTiles.h"

#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/States/TileStateNeeds.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelSlotKind.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"

UClass* LevelTiles::GetPrefabClass(const ELevelTileRole Role)
{
	switch (Role)
	{
	case ELevelTileRole::Cover:
	case ELevelTileRole::Pillar: return ALevelCover::StaticClass();
	case ELevelTileRole::Exit: return ALevelExit::StaticClass();
	case ELevelTileRole::Door: return ALevelDoor::StaticClass();
	case ELevelTileRole::ElevatorCab: return ALevelElevatorCab::StaticClass();
	case ELevelTileRole::Shop:
	case ELevelTileRole::Core: return ALevelCoreTileActor::StaticClass();
	case ELevelTileRole::Structure: return ALevelStructureTileActor::StaticClass();
	default: return ALevelTileActor::StaticClass();
	}
}

ELevelTileRole LevelTiles::GetRole(const FLevelRoomPiece& Piece)
{
	switch (Piece.Kind)
	{
	case ELevelRoomPieceKind::Ramp: return ELevelTileRole::Elevator;
	case ELevelRoomPieceKind::Wall: return ELevelTileRole::Wall;
	case ELevelRoomPieceKind::Door: return ELevelTileRole::Door;
	case ELevelRoomPieceKind::Chamfer: return Piece.Chamfer.Kind == ELevelChamferKind::Half ? ELevelTileRole::ChamferHalf : ELevelTileRole::ChamferCorner;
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
	Query.bStation = Piece.bStation;
	return Query;
}

namespace LevelTilesPick
{
	/** Usable entries of the query's role that support its states. */
	TArray<FLevelTileSetEntry> FindCandidates(const ULevelTileSet& Set, const FLevelTileQuery& Query)
	{
		TArray<FLevelTileSetEntry> Candidates;
		const FLevelTileSetRole* Role = Set.FindRole(Query.Role);
		if (Role)
		{
			for (const FLevelTileSetEntry& Entry : Role->Entries)
			{
				const bool bFits = Query.Role != ELevelTileRole::ChamferCorner || LevelTiles::HoldsStation(Entry.TileClass) == Query.bStation;
				if (bFits && Entry.IsUsable() && TileStateNeeds::IsMetBy(Query.States, Entry.TileClass))
				{
					Candidates.Add(Entry);
				}
			}
		}
		return Candidates;
	}
}

bool LevelTiles::HoldsStation(const TSoftClassPtr<ALevelTileActor>& TileClass)
{
	return LevelSlots::Collect(TileClass.LoadSynchronous()).ContainsByPredicate([](const FLevelTileSlot& Slot) { return Slot.Accepts(ELevelSlotKind::Station); });
}

int32 LevelTiles::MakePieceSeed(const int32 LevelSeed, const int32 PieceIndex)
{
	return static_cast<int32>(HashCombine(::GetTypeHash(LevelSeed), ::GetTypeHash(PieceIndex)));
}

TSoftClassPtr<ALevelTileActor> LevelTiles::Pick(const ULevelTileSet& Set, const FLevelTileQuery& Query, const int32 Seed)
{
	const TArray<FLevelTileSetEntry> Candidates = LevelTilesPick::FindCandidates(Set, Query);
	float Total = 0.f;
	for (const FLevelTileSetEntry& Candidate : Candidates)
	{
		Total += Candidate.Weight;
	}
	// Mixed so that neighbouring seeds (piece indices) do not roll neighbouring numbers.
	float Roll = FRandomStream(static_cast<int32>(FCrc::MemCrc32(&Seed, sizeof(Seed)))).FRand() * Total;
	for (const FLevelTileSetEntry& Candidate : Candidates)
	{
		Roll -= Candidate.Weight;
		if (Roll < 0.f)
		{
			return Candidate.TileClass;
		}
	}
	return Candidates.IsEmpty() ? TSoftClassPtr<ALevelTileActor>() : Candidates.Last().TileClass;
}
