#include "LevelGen/Rooms/LevelRoomCores.h"

#include "Algo/AllOf.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomPointTiles.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "TypicalShooter.h"

namespace LevelRoomCoresImpl
{
	bool IsFloorFor(const FLevelRoomLayout& Layout, const int32 Block, const FLevelCell& Cell, const bool bDoorsAllowed)
	{
		return Layout.GetBlockAt(Cell) == Block && !Layout.IsRampCell(Cell) && !Layout.IsStairCell(Cell)
			&& (bDoorsAllowed || !Layout.HasDoorAt(Cell));
	}

	/** Rewards of Block that need a tile of their own beside a core with CorePoints reward points (TileOccupancy R4). */
	int32 CountRewardTiles(const FLevelRoomLayout& Layout, const int32 Block, const int32 CorePoints)
	{
		const int32 Rewards = Layout.Rewards.FilterByPredicate([&Layout, Block](const FLevelRewardSpot& Spot)
		{
			return Layout.GetBlockAt(Spot.Cell) == Block;
		}).Num();
		return FMath::Max(0, Rewards - CorePoints);
	}

	/**
	 * One tile per cell (TileOccupancy R4): a core leaves free cells for the reward tiles of the rewards it has no point
	 * for and, in a fight block, a spawn cell if it has no spawn points itself (B6).
	 */
	void KeepRoom(const FLevelRoomLayout& Layout, const int32 Block, const ALevelCoreTileActor& Core, TArray<FLevelCorePlacement>& Fits)
	{
		const FLevelTilePoints Points = LevelTilePoints::Collect(Core.GetClass());
		const int32 RewardTiles = CountRewardTiles(Layout, Block, Points.Rewards.Num());
		const int32 SpawnCells = LevelRoomPointTiles::IsFightBlock(Layout, Block) && Points.Spawns.IsEmpty() ? 1 : 0;
		if (RewardTiles + SpawnCells == 0)
		{
			return;
		}
		Fits.RemoveAll([&](const FLevelCorePlacement& Fit)
		{
			const TSet<FLevelCell> Taken(Fit.GetTakenCells());
			const TArray<FLevelCell>& Cells = Layout.Blocks[Block].Cells;
			const int32 Free = Cells.FilterByPredicate([&](const FLevelCell& Cell)
			{
				return !Taken.Contains(Cell) && !Layout.IsRampCell(Cell) && !Layout.IsStairCell(Cell);
			}).Num();
			const bool bSpawn = SpawnCells == 0 || Cells.ContainsByPredicate([&](const FLevelCell& Cell) { return LevelRoomPointTiles::IsSpawnCell(Layout, Cell, Taken); });
			return Free < RewardTiles + SpawnCells || !bSpawn;
		});
	}

	/** In an arena, a core's Solid / Cover cells leave the rest walkable (CoreEditor R2). */
	void KeepWalkable(const FLevelRoomLayout& Layout, const int32 Block, TArray<FLevelCorePlacement>& Fits)
	{
		if (Layout.Blocks[Block].IsArena())
		{
			Fits.RemoveAll([&](const FLevelCorePlacement& Fit) { return !LevelRooms::IsArenaWalkable(Layout, Block, TSet<FLevelCell>(Fit.GetBlockingCells())); });
		}
	}

	bool HasDoorBetween(const FLevelRoomLayout& Layout, const FLevelCell& A, const FLevelCell& B)
	{
		return Layout.Doors.ContainsByPredicate([&A, &B](const FLevelDoor& Door)
		{
			return (Door.Cell == A && Door.GetOtherCell() == B) || (Door.Cell == B && Door.GetOtherCell() == A);
		});
	}

	/** A shop tile's back (its +X) is at a wall with no door in it or beside it: offers face who comes in, the way is free (TileActor R13). */
	void KeepBackAtWall(const FLevelRoomLayout& Layout, const int32 Block, TArray<FLevelCorePlacement>& Fits)
	{
		Fits.RemoveAll([&Layout, Block](const FLevelCorePlacement& Fit)
		{
			const ELevelCellDir Back = LevelCells::FromIndex(Fit.Rotation);
			bool bDoor = false;
			for (const int32 Side : {-1, 0, 1})
			{
				bDoor |= HasDoorBetween(Layout, Fit.Anchor, LevelCells::GetNeighbor(Fit.Anchor, LevelCells::Turn(Back, Side)));
			}
			return bDoor || Layout.GetBlockAt(LevelCells::GetNeighbor(Fit.Anchor, Back)) == Block;
		});
	}

	FLevelCorePlacement MakePlacement(FLevelCorePlacement Placement, const TArray<FLevelPlacedTileCell>& Placed)
	{
		for (const FLevelPlacedTileCell& Cell : Placed)
		{
			Placement.Cells.Add(Cell.Cell);
			Placement.Roles.Add(Cell.Role);
		}
		return Placement;
	}

	/** The core whose shape the block has, where the plan put it. */
	TOptional<FLevelCorePlacement> PlacePlanned(const FLevelBlockCore& Planned, const int32 Block, const TArray<const ALevelCoreTileActor*>& Cores,
		const TArray<FLevelCoreCandidate>& Candidates)
	{
		const FLevelCoreCandidate* Candidate = Candidates.FindByPredicate([&Planned](const FLevelCoreCandidate& Other) { return Other.Entry == Planned.Entry; });
		if (!Candidate || !Cores.IsValidIndex(Candidate->Core))
		{
			return {};
		}
		return MakePlacement({Block, Candidate->Core, Planned.Anchor, Planned.Steps}, Cores[Candidate->Core]->GetPlacedCells(Planned.Anchor, Planned.Steps));
	}

	TOptional<FLevelCorePlacement> PlaceInBlock(const FLevelRoomLayout& Layout, const int32 Block,
		const TArray<const ALevelCoreTileActor*>& Cores, TArray<FLevelCoreCandidate> Candidates, const float Chance, FRandomStream& Random)
	{
		if (Layout.Blocks[Block].Core.Entry != INDEX_NONE)
		{
			return PlacePlanned(Layout.Blocks[Block].Core, Block, Cores, Candidates);
		}
		if (Random.FRand() >= Chance || !LevelRoomCores::CanHoldCore(Layout.Blocks[Block].Kind))
		{
			return {};
		}
		Candidates.RemoveAll([&Cores](const FLevelCoreCandidate& Candidate) { return !Cores.IsValidIndex(Candidate.Core) || !Cores[Candidate.Core] || Candidate.Weight <= 0.f; });
		for (int32 Core = LevelRoomCores::TakeByWeight(Candidates, Random); Core != INDEX_NONE; Core = LevelRoomCores::TakeByWeight(Candidates, Random))
		{
			TArray<FLevelCorePlacement> Fits = LevelRoomCores::FindFits(Layout, Block, *Cores[Core]);
			KeepRoom(Layout, Block, *Cores[Core], Fits);
			KeepWalkable(Layout, Block, Fits);
			if (Layout.Blocks[Block].Kind == ELevelRoomKind::Shop)
			{
				KeepBackAtWall(Layout, Block, Fits);
			}
			if (!Fits.IsEmpty())
			{
				FLevelCorePlacement Placement = MoveTemp(Fits[Random.RandRange(0, Fits.Num() - 1)]);
				Placement.Core = Core;
				return Placement;
			}
			UE_LOG(LogTypicalShooter, Verbose, TEXT("Core %s fits nowhere in block %d"), *GetNameSafe(Cores[Core]), Block);
		}
		return {};
	}
}

TArray<FLevelCell> FLevelCorePlacement::GetCellsOf(const TFunctionRef<bool(ELevelTileCellRole)> Filter) const
{
	TArray<FLevelCell> Result;
	for (int32 Index = 0; Index < Cells.Num(); ++Index)
	{
		if (Filter(Roles.IsValidIndex(Index) ? Roles[Index] : ELevelTileCellRole::Solid))
		{
			Result.Add(Cells[Index]);
		}
	}
	return Result;
}

TArray<FLevelCell> FLevelCorePlacement::GetTakenCells() const
{
	return GetCellsOf([](const ELevelTileCellRole Role) { return Role != ELevelTileCellRole::Free; });
}

TArray<FLevelCell> FLevelCorePlacement::GetBlockingCells() const
{
	return GetCellsOf(&LevelTileCells::IsBlocking);
}

int32 LevelRoomCores::TakeByWeight(TArray<FLevelCoreCandidate>& Candidates, FRandomStream& Random)
{
	float Total = 0.f;
	for (const FLevelCoreCandidate& Candidate : Candidates)
	{
		Total += Candidate.Weight;
	}
	if (Total <= 0.f)
	{
		return INDEX_NONE;
	}
	float Roll = Random.FRandRange(0.f, Total);
	for (int32 Slot = 0; Slot < Candidates.Num(); ++Slot)
	{
		Roll -= Candidates[Slot].Weight;
		if (Roll <= 0.f || Slot == Candidates.Num() - 1)
		{
			const int32 Picked = Candidates[Slot].Core;
			Candidates.RemoveAt(Slot);
			return Picked;
		}
	}
	return INDEX_NONE;
}

bool LevelRoomCores::CanHoldCore(const ELevelRoomKind Kind)
{
	return Kind != ELevelRoomKind::Corridor && Kind != ELevelRoomKind::Entrance && Kind != ELevelRoomKind::MainExit
		&& Kind != ELevelRoomKind::BonusElevator;
}

ELevelTileRole LevelRoomCores::GetTileRole(const ELevelRoomKind Kind)
{
	return Kind == ELevelRoomKind::Shop ? ELevelTileRole::Shop : ELevelTileRole::Core;
}

TArray<TArray<FLevelCoreCandidate>> LevelRoomCores::GatherCandidates(const FLevelRoomLayout& Layout,
	const TArray<const ULevelTileSet*>& BlockSets, TArray<const ALevelCoreTileActor*>& Cores)
{
	TArray<TArray<FLevelCoreCandidate>> Result;
	Result.SetNum(Layout.Blocks.Num());
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		const ULevelTileSet* Set = BlockSets.IsValidIndex(Block) ? BlockSets[Block] : nullptr;
		const FLevelTileSetRole* Role = Set && CanHoldCore(Layout.Blocks[Block].Kind) ? Set->FindRole(GetTileRole(Layout.Blocks[Block].Kind)) : nullptr;
		for (int32 Entry = 0; Role && Entry < Role->Entries.Num(); ++Entry)
		{
			if (const ALevelCoreTileActor* Core = Cast<ALevelCoreTileActor>(Role->Entries[Entry].LoadTile()))
			{
				Result[Block].Add({Cores.AddUnique(Core), Role->Entries[Entry].Weight, Entry});
			}
		}
	}
	return Result;
}

TArray<FLevelCorePlacement> LevelRoomCores::FindFits(const FLevelRoomLayout& Layout, const int32 Block, const ALevelCoreTileActor& Core)
{
	TArray<FLevelCorePlacement> Fits;
	for (const FLevelCell& Anchor : Layout.Blocks[Block].Cells)
	{
		for (int32 Rotation = 0; Rotation < HexFaces::Num; ++Rotation)
		{
			const TArray<FLevelPlacedTileCell> Placed = Core.GetPlacedCells(Anchor, Rotation);
			if (Algo::AllOf(Placed, [&](const FLevelPlacedTileCell& Cell) { return LevelRoomCoresImpl::IsFloorFor(Layout, Block, Cell.Cell, Core.bAllowsDoorCells); }))
			{
				Fits.Add(LevelRoomCoresImpl::MakePlacement({Block, INDEX_NONE, Anchor, Rotation}, Placed));
			}
		}
	}
	return Fits;
}

TArray<FLevelCorePlacement> LevelRoomCores::Place(const FLevelRoomLayout& Layout, const TArray<const ALevelCoreTileActor*>& Cores,
	const TArray<TArray<FLevelCoreCandidate>>& Candidates, const FLevelCoreChances& Chances, const int32 Seed)
{
	TArray<FLevelCorePlacement> Placements;
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		FRandomStream Random(HashCombine(GetTypeHash(Seed), GetTypeHash(Block)));
		if (TOptional<FLevelCorePlacement> Placement = LevelRoomCoresImpl::PlaceInBlock(Layout, Block, Cores,
			Candidates.IsValidIndex(Block) ? Candidates[Block] : TArray<FLevelCoreCandidate>(), Chances.Get(Layout.Blocks[Block].Kind), Random))
		{
			Placements.Add(MoveTemp(Placement.GetValue()));
		}
	}
	return Placements;
}

int32 LevelRoomCores::CountCells(const TArray<FLevelCorePlacement>& Placements, const int32 Block, const ELevelTileCellRole Role)
{
	int32 Count = 0;
	for (const FLevelCorePlacement& Placement : Placements)
	{
		Count += Placement.Block == Block ? Placement.GetCellsOf([Role](const ELevelTileCellRole Other) { return Other == Role; }).Num() : 0;
	}
	return Count;
}

TArray<const ALevelCoreTileActor*> LevelRoomCores::GetBlockCores(const TArray<FLevelCorePlacement>& Placements,
	const TArray<const ALevelCoreTileActor*>& Cores, const int32 BlockCount)
{
	TArray<const ALevelCoreTileActor*> Result;
	Result.Init(nullptr, BlockCount);
	for (const FLevelCorePlacement& Placement : Placements)
	{
		if (Result.IsValidIndex(Placement.Block) && Cores.IsValidIndex(Placement.Core))
		{
			Result[Placement.Block] = Cores[Placement.Core];
		}
	}
	return Result;
}
