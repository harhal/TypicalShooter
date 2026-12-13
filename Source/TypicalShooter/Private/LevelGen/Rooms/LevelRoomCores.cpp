#include "LevelGen/Rooms/LevelRoomCores.h"

#include "Algo/AllOf.h"
#include "LevelGen/Rooms/LevelRoomPointTiles.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "TypicalShooter.h"

namespace LevelRoomCoresImpl
{
	bool IsFloorFor(const FLevelRoomLayout& Layout, const int32 Block, const FLevelCell& Cell, const bool bDoorsAllowed)
	{
		return Layout.GetBlockAt(Cell) == Block && !Layout.IsRampCell(Cell) && !Layout.IsStairCell(Cell)
			&& (bDoorsAllowed || !Layout.HasDoorAt(Cell));
	}

	/** A core of Candidates (indices into Cores) by weight, removed from Candidates; INDEX_NONE if none has a weight. */
	int32 TakeByWeight(const TArray<const ULevelCoreTile*>& Cores, TArray<int32>& Candidates, FRandomStream& Random)
	{
		float Total = 0.f;
		for (const int32 Index : Candidates)
		{
			Total += Cores[Index]->Weight;
		}
		if (Total <= 0.f)
		{
			return INDEX_NONE;
		}
		float Roll = Random.FRandRange(0.f, Total);
		for (int32 Slot = 0; Slot < Candidates.Num(); ++Slot)
		{
			Roll -= Cores[Candidates[Slot]]->Weight;
			if (Roll <= 0.f || Slot == Candidates.Num() - 1)
			{
				const int32 Picked = Candidates[Slot];
				Candidates.RemoveAt(Slot);
				return Picked;
			}
		}
		return INDEX_NONE;
	}

	/** Enemies must have somewhere to appear (B6): in a fight block a core without spawn points leaves a spawn cell free. */
	void KeepSpawnCell(const FLevelRoomLayout& Layout, const int32 Block, const ULevelCoreTile& Core, TArray<FLevelCorePlacement>& Fits)
	{
		if (!LevelRoomPointTiles::IsFightBlock(Layout, Block) || !LevelTilePoints::Collect(Core.Prefab.Get()).Spawns.IsEmpty())
		{
			return;
		}
		Fits.RemoveAll([&Layout, Block](const FLevelCorePlacement& Fit)
		{
			const TSet<FLevelCell> Taken(Fit.Cells);
			return !Layout.Blocks[Block].Cells.ContainsByPredicate([&](const FLevelCell& Cell) { return LevelRoomPointTiles::IsSpawnCell(Layout, Cell, Taken); });
		});
	}

	TOptional<FLevelCorePlacement> PlaceInBlock(const FLevelRoomLayout& Layout, const int32 Block,
		const TArray<const ULevelCoreTile*>& Cores, const float Chance, FRandomStream& Random)
	{
		if (Random.FRand() >= Chance)
		{
			return {};
		}
		TArray<int32> Candidates;
		for (int32 Index = 0; Index < Cores.Num(); ++Index)
		{
			if (Cores[Index] && Cores[Index]->Weight > 0.f && LevelRoomCores::AcceptsKind(*Cores[Index], Layout.Blocks[Block].Kind))
			{
				Candidates.Add(Index);
			}
		}
		for (int32 Core = TakeByWeight(Cores, Candidates, Random); Core != INDEX_NONE; Core = TakeByWeight(Cores, Candidates, Random))
		{
			TArray<FLevelCorePlacement> Fits = LevelRoomCores::FindFits(Layout, Block, *Cores[Core]);
			KeepSpawnCell(Layout, Block, *Cores[Core], Fits);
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

bool LevelRoomCores::CanHoldCore(const ELevelRoomKind Kind)
{
	return Kind != ELevelRoomKind::Corridor && Kind != ELevelRoomKind::Entrance && Kind != ELevelRoomKind::MainExit
		&& Kind != ELevelRoomKind::BonusElevator;
}

bool LevelRoomCores::AcceptsKind(const ULevelCoreTile& Core, const ELevelRoomKind Kind)
{
	return CanHoldCore(Kind) && (Core.RoomKinds.IsEmpty() || Core.RoomKinds.Contains(Kind));
}

TArray<FLevelCorePlacement> LevelRoomCores::FindFits(const FLevelRoomLayout& Layout, const int32 Block, const ULevelCoreTile& Core)
{
	TArray<FLevelCorePlacement> Fits;
	for (const FLevelCell& Anchor : Layout.Blocks[Block].Cells)
	{
		for (int32 Rotation = 0; Rotation < HexFaces::Num; ++Rotation)
		{
			TArray<FLevelCell> Cells = Core.GetCells(Anchor, Rotation);
			if (Algo::AllOf(Cells, [&](const FLevelCell& Cell) { return LevelRoomCoresImpl::IsFloorFor(Layout, Block, Cell, Core.bAllowsDoorCells); }))
			{
				Fits.Add({Block, INDEX_NONE, Anchor, Rotation, MoveTemp(Cells)});
			}
		}
	}
	return Fits;
}

TArray<FLevelCorePlacement> LevelRoomCores::Place(const FLevelRoomLayout& Layout, const TArray<const ULevelCoreTile*>& Cores,
	const FLevelCoreChances& Chances, const int32 Seed)
{
	TArray<FLevelCorePlacement> Placements;
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		FRandomStream Random(HashCombine(GetTypeHash(Seed), GetTypeHash(Block)));
		if (TOptional<FLevelCorePlacement> Placement = LevelRoomCoresImpl::PlaceInBlock(Layout, Block, Cores, Chances.Get(Layout.Blocks[Block].Kind), Random))
		{
			Placements.Add(MoveTemp(Placement.GetValue()));
		}
	}
	return Placements;
}

TArray<const ULevelCoreTile*> LevelRoomCores::GetBlockCores(const TArray<FLevelCorePlacement>& Placements,
	const TArray<const ULevelCoreTile*>& Cores, const int32 BlockCount)
{
	TArray<const ULevelCoreTile*> Result;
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
