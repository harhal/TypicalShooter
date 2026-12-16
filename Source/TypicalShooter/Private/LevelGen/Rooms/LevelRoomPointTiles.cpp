#include "LevelGen/Rooms/LevelRoomPointTiles.h"

#include "HhGridFunctions.h"
#include "Algo/StableSort.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"

namespace LevelRoomPointTilesImpl
{
	TArray<FLevelCell> GetDoorCells(const FLevelRoomLayout& Layout, const int32 Block)
	{
		TArray<FLevelCell> Cells;
		for (const int32 Door : Layout.GetDoorsOf(Block))
		{
			const FLevelDoor& Found = Layout.Doors[Door];
			Cells.AddUnique(Found.BlockA == Block ? Found.Cell : Found.GetOtherCell());
		}
		return Cells;
	}

	int32 GetDoorDistance(const FLevelCell& Cell, const TArray<FLevelCell>& Doors)
	{
		int32 Nearest = MAX_int32;
		for (const FLevelCell& Door : Doors)
		{
			Nearest = FMath::Min(Nearest, UHhGridFunctions::GetHexDistance(Cell.Hex, Door.Hex) + FMath::Abs(Cell.Layer - Door.Layer));
		}
		return Nearest;
	}

	void PickInArena(const FLevelRoomLayout& Layout, const int32 Block, const TSet<FLevelCell>& Taken, const FLevelPointTileParams& Params,
		FRandomStream& Random, TArray<FLevelCell>& Out)
	{
		TArray<FLevelCell> Cells = Layout.Blocks[Block].Cells.FilterByPredicate([&](const FLevelCell& Cell) { return LevelRoomPointTiles::IsSpawnCell(Layout, Cell, Taken); });
		for (int32 Index = Cells.Num() - 1; Index > 0; --Index)
		{
			Cells.Swap(Index, Random.RandRange(0, Index));
		}
		const TArray<FLevelCell> Doors = GetDoorCells(Layout, Block);
		Algo::StableSortBy(Cells, [&Doors](const FLevelCell& Cell) { return -GetDoorDistance(Cell, Doors); });
		const int32 Wanted = FMath::Max(Params.MinSpawnPerArena, FMath::RoundToInt32(Params.SpawnPerCell * Layout.Blocks[Block].Cells.Num()));
		Out.Append(Cells.GetData(), FMath::Min(Wanted, Cells.Num()));
	}
}

bool LevelRoomPointTiles::IsFightBlock(const FLevelRoomLayout& Layout, const int32 Block)
{
	// Only arenas have an encounter; a puzzle elsewhere has no follow-up fight (LevelRoomRewards).
	return Layout.Blocks[Block].IsArena();
}

bool LevelRoomPointTiles::IsSpawnCell(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const TSet<FLevelCell>& Taken)
{
	return !Layout.IsRampCell(Cell) && !Layout.IsStairCell(Cell) && !Taken.Contains(Cell)
		&& !Layout.Rewards.ContainsByPredicate([&Cell](const FLevelRewardSpot& Spot) { return Spot.Cell == Cell; });
}

TArray<FLevelCell> LevelRoomPointTiles::PickSpawnCells(const FLevelRoomLayout& Layout, const TSet<FLevelCell>& Taken,
	const FLevelPointTileParams& Params, const int32 Seed)
{
	TArray<FLevelCell> Result;
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		if (IsFightBlock(Layout, Block))
		{
			FRandomStream Random(HashCombine(GetTypeHash(Seed), GetTypeHash(Block)));
			LevelRoomPointTilesImpl::PickInArena(Layout, Block, Taken, Params, Random, Result);
		}
	}
	return Result;
}

TArray<FLevelCell> LevelRoomPointTiles::PickRewardCells(const FLevelRoomLayout& Layout, const TMap<int32, int32>& CorePoints)
{
	TArray<FLevelCell> Result;
	TMap<int32, int32> Left = CorePoints;
	for (const FLevelRewardSpot& Spot : Layout.Rewards)
	{
		if (Spot.Kind == ELevelRewardKind::Elevator)
		{
			continue;
		}
		// The core's points go to the room's first rewards.
		int32* Points = Left.Find(Layout.GetBlockAt(Spot.Cell));
		if (Points && *Points > 0)
		{
			--*Points;
			continue;
		}
		Result.AddUnique(Spot.Cell);
	}
	return Result;
}
