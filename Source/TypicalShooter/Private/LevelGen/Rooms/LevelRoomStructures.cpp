#include "LevelGen/Rooms/LevelRoomStructures.h"

#include "Algo/AllOf.h"
#include "Hex/HexFaces.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelRoomStructuresImpl
{
	bool IsInBlock(const FLevelRoomLayout& Layout, const int32 Block, const FLevelCell& Cell)
	{
		return Layout.GetBlockAt(Cell) == Block && !Layout.IsRampCell(Cell) && !Layout.IsStairCell(Cell);
	}

	bool Fits(const FLevelRoomLayout& Layout, const int32 Block, const FLevelPlacedTileCell& Cell, const FLevelStructureSpace& Space)
	{
		if (!IsInBlock(Layout, Block, Cell.Cell))
		{
			return false;
		}
		return Cell.Role == ELevelTileCellRole::Free || (!Layout.HasDoorAt(Cell.Cell) && !Space.Taken.Contains(Cell.Cell));
	}

	bool KeepsRoom(const FLevelRoomLayout& Layout, const int32 Block, const FLevelStructurePlacement& Fit, const FLevelStructureSpace& Space)
	{
		TSet<FLevelCell> Blocked = Space.Blocked;
		Blocked.Append(Fit.GetBlockingCells());
		if (!LevelRooms::IsArenaWalkable(Layout, Block, Blocked))
		{
			return false;
		}
		const int32 KeepFree = Space.KeepFree.IsValidIndex(Block) ? Space.KeepFree[Block] : 0;
		const TSet<FLevelCell> Taken(Fit.GetTakenCells());
		const int32 Free = Layout.Blocks[Block].Cells.FilterByPredicate([&](const FLevelCell& Cell)
		{
			return IsInBlock(Layout, Block, Cell) && !Space.Taken.Contains(Cell) && !Taken.Contains(Cell);
		}).Num();
		return Free >= KeepFree;
	}

	void Claim(const FLevelStructurePlacement& Placement, FLevelStructureSpace& Space)
	{
		Space.Taken.Append(Placement.GetTakenCells());
		Space.Blocked.Append(Placement.GetBlockingCells());
	}

	TOptional<FLevelStructurePlacement> PlaceOne(const FLevelRoomLayout& Layout, const int32 Block, const TArray<const ALevelStructureTileActor*>& Structures,
		TArray<FLevelCoreCandidate> Candidates, const FLevelStructureSpace& Space, FRandomStream& Random)
	{
		for (int32 Structure = LevelRoomCores::TakeByWeight(Candidates, Random); Structure != INDEX_NONE; Structure = LevelRoomCores::TakeByWeight(Candidates, Random))
		{
			TArray<FLevelStructurePlacement> Fits = LevelRoomStructures::FindFits(Layout, Block, *Structures[Structure], Space);
			if (!Fits.IsEmpty())
			{
				FLevelStructurePlacement Placement = MoveTemp(Fits[Random.RandRange(0, Fits.Num() - 1)]);
				Placement.Structure = Structure;
				return Placement;
			}
		}
		return {};
	}
}

TArray<FLevelCell> FLevelStructurePlacement::GetTakenCells() const
{
	TArray<FLevelCell> Result;
	for (const FLevelPlacedTileCell& Cell : Cells)
	{
		if (Cell.Role != ELevelTileCellRole::Free)
		{
			Result.Add(Cell.Cell);
		}
	}
	return Result;
}

TArray<FLevelCell> FLevelStructurePlacement::GetBlockingCells() const
{
	TArray<FLevelCell> Result;
	for (const FLevelPlacedTileCell& Cell : Cells)
	{
		if (LevelTileCells::IsBlocking(Cell.Role))
		{
			Result.Add(Cell.Cell);
		}
	}
	return Result;
}

bool LevelRoomStructures::CanHoldStructure(const ELevelRoomKind Kind)
{
	return Kind == ELevelRoomKind::BigArena || Kind == ELevelRoomKind::SmallArena || Kind == ELevelRoomKind::BossArena
		|| Kind == ELevelRoomKind::Corridor;
}

TArray<TArray<FLevelCoreCandidate>> LevelRoomStructures::GatherCandidates(const FLevelRoomLayout& Layout,
	const TArray<const ULevelTileSet*>& BlockSets, TArray<const ALevelStructureTileActor*>& Structures)
{
	TArray<TArray<FLevelCoreCandidate>> Result;
	Result.SetNum(Layout.Blocks.Num());
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		const ULevelTileSet* Set = BlockSets.IsValidIndex(Block) ? BlockSets[Block] : nullptr;
		const FLevelTileSetRole* Role = Set && CanHoldStructure(Layout.Blocks[Block].Kind) ? Set->FindRole(ELevelTileRole::Structure) : nullptr;
		for (const FLevelTileSetEntry& Entry : Role ? Role->Entries : TArray<FLevelTileSetEntry>())
		{
			if (const ALevelStructureTileActor* Structure = Cast<ALevelStructureTileActor>(Entry.LoadTile()))
			{
				Result[Block].Add({Structures.AddUnique(Structure), Entry.Weight});
			}
		}
	}
	return Result;
}

TArray<FLevelStructurePlacement> LevelRoomStructures::FindFits(const FLevelRoomLayout& Layout, const int32 Block, const ALevelStructureTileActor& Structure,
	const FLevelStructureSpace& Space)
{
	using namespace LevelRoomStructuresImpl;
	TArray<FLevelStructurePlacement> Result;
	for (const FLevelCell& Anchor : Layout.Blocks[Block].Cells)
	{
		for (int32 Rotation = 0; Rotation < HexFaces::Num; ++Rotation)
		{
			FLevelStructurePlacement Fit{Block, INDEX_NONE, Anchor, Rotation, Structure.GetPlacedCells(Anchor, Rotation)};
			if (Algo::AllOf(Fit.Cells, [&](const FLevelPlacedTileCell& Cell) { return Fits(Layout, Block, Cell, Space); }) && KeepsRoom(Layout, Block, Fit, Space))
			{
				Result.Add(MoveTemp(Fit));
			}
		}
	}
	return Result;
}

TArray<FLevelStructurePlacement> LevelRoomStructures::Place(const FLevelRoomLayout& Layout, const TArray<const ALevelStructureTileActor*>& Structures,
	const TArray<TArray<FLevelCoreCandidate>>& Candidates, FLevelStructureSpace Space, const FLevelStructureChances& Chances, const int32 Seed)
{
	TArray<FLevelStructurePlacement> Placements;
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		TArray<FLevelCoreCandidate> BlockCandidates = Candidates.IsValidIndex(Block) ? Candidates[Block] : TArray<FLevelCoreCandidate>();
		BlockCandidates.RemoveAll([&Structures](const FLevelCoreCandidate& Candidate)
		{
			return !Structures.IsValidIndex(Candidate.Core) || !Structures[Candidate.Core] || Candidate.Weight <= 0.f;
		});
		const ELevelRoomKind Kind = Layout.Blocks[Block].Kind;
		FRandomStream Random(HashCombine(GetTypeHash(Seed), GetTypeHash(Block)));
		for (int32 Try = 0; Try < Chances.GetMax(Kind) && !BlockCandidates.IsEmpty(); ++Try)
		{
			if (Random.FRand() >= Chances.GetChance(Kind))
			{
				continue;
			}
			if (TOptional<FLevelStructurePlacement> Placement = LevelRoomStructuresImpl::PlaceOne(Layout, Block, Structures, BlockCandidates, Space, Random))
			{
				LevelRoomStructuresImpl::Claim(*Placement, Space);
				Placements.Add(MoveTemp(Placement.GetValue()));
			}
		}
	}
	return Placements;
}
