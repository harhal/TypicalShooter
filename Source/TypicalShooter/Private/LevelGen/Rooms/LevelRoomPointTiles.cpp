#include "LevelGen/Rooms/LevelRoomPointTiles.h"

#include "HhGridFunctions.h"
#include "Algo/StableSort.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"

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

	/** The free cell of From's block nearest to From (hex distance + layers; ties in block order). */
	TOptional<FLevelCell> FindNearestFree(const FLevelRoomLayout& Layout, const FLevelCell& From, const FLevelCellOccupancy& Occupancy)
	{
		TOptional<FLevelCell> Nearest;
		int32 Best = MAX_int32;
		for (const FLevelCell& Cell : Layout.Blocks[Layout.GetBlockAt(From)].Cells)
		{
			const int32 Distance = UHhGridFunctions::GetHexDistance(Cell.Hex, From.Hex) + FMath::Abs(Cell.Layer - From.Layer);
			if (Occupancy.IsFree(Cell) && Distance < Best)
			{
				Best = Distance;
				Nearest = Cell;
			}
		}
		return Nearest;
	}

	void PickInArena(const FLevelRoomLayout& Layout, const int32 Block, const TSet<FLevelCell>& Taken, const int32 Wanted,
		FRandomStream& Random, TArray<FLevelCell>& Out)
	{
		TArray<FLevelCell> Cells = Layout.Blocks[Block].Cells.FilterByPredicate([&](const FLevelCell& Cell) { return LevelRoomPointTiles::IsSpawnCell(Layout, Cell, Taken); });
		for (int32 Index = Cells.Num() - 1; Index > 0; --Index)
		{
			Cells.Swap(Index, Random.RandRange(0, Index));
		}
		const TArray<FLevelCell> Doors = GetDoorCells(Layout, Block);
		Algo::StableSortBy(Cells, [&Doors](const FLevelCell& Cell) { return -GetDoorDistance(Cell, Doors); });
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
	const TMap<int32, int32>& Counts, const int32 Seed)
{
	TArray<FLevelCell> Result;
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		const int32 Wanted = Counts.FindRef(Block);
		if (IsFightBlock(Layout, Block) && Wanted > 0)
		{
			FRandomStream Random(HashCombine(GetTypeHash(Seed), GetTypeHash(Block)));
			LevelRoomPointTilesImpl::PickInArena(Layout, Block, Taken, Wanted, Random, Result);
		}
	}
	return Result;
}

TArray<FLevelRewardTile> LevelRoomPointTiles::PlaceRewardTiles(const FLevelRoomLayout& Layout, const TMap<int32, int32>& CorePoints,
	FLevelCellOccupancy& Occupancy)
{
	// The rewards that need a tile: the core's points go to the room's first rewards.
	TArray<int32> Wanted;
	TMap<int32, int32> Left = CorePoints;
	for (int32 Reward = 0; Reward < Layout.Rewards.Num(); ++Reward)
	{
		const FLevelRewardSpot& Spot = Layout.Rewards[Reward];
		int32* Points = Left.Find(Layout.GetBlockAt(Spot.Cell));
		if (Spot.Kind == ELevelRewardKind::Elevator || (Points && (*Points)-- > 0))
		{
			continue;
		}
		Wanted.Add(Reward);
	}
	// Own cells first, so a moved tile takes no other reward's cell.
	TArray<FLevelRewardTile> Tiles;
	TArray<int32> Moved;
	for (const int32 Reward : Wanted)
	{
		const FLevelCell& Cell = Layout.Rewards[Reward].Cell;
		if (Occupancy.Claim({Cell}, ELevelTileRole::RewardPoint))
		{
			Tiles.Add({Reward, Cell});
		}
		else
		{
			Moved.Add(Reward);
		}
	}
	for (const int32 Reward : Moved)
	{
		if (const TOptional<FLevelCell> Cell = LevelRoomPointTilesImpl::FindNearestFree(Layout, Layout.Rewards[Reward].Cell, Occupancy))
		{
			Occupancy.Claim({*Cell}, ELevelTileRole::RewardPoint);
			Tiles.Add({Reward, *Cell});
		}
	}
	Tiles.Sort([](const FLevelRewardTile& A, const FLevelRewardTile& B) { return A.Reward < B.Reward; });
	return Tiles;
}
