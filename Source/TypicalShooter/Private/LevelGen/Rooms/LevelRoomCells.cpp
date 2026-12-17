#include "LevelGen/Rooms/LevelRoomCells.h"

namespace LevelRoomCellsImpl
{
	bool IsDoorCell(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		return Layout.Doors.ContainsByPredicate([&Cell](const FLevelDoor& Door) { return Door.Cell == Cell || Door.GetOtherCell() == Cell; });
	}
}

TArray<FLevelCell> LevelRoomCells::Rank(const FLevelRoomLayout& Layout, const int32 Arena, FRandomStream& Random)
{
	TArray<FLevelCell> Cells = Layout.Blocks[Arena].Cells;
	for (int32 Index = Cells.Num() - 1; Index > 0; --Index)
	{
		Cells.Swap(Index, Random.RandRange(0, Index));
	}
	// Nothing stands on a two layer arena's ramp (LevelGenerationRules A5).
	Cells.RemoveAll([&Layout](const FLevelCell& Cell) { return Layout.IsRampCell(Cell); });
	auto Score = [&Layout, Arena](const FLevelCell& Cell)
	{
		int32 Inner = 0;
		for (const FLevelCell& Neighbor : LevelCells::GetFaceNeighbors(Cell))
		{
			Inner += Layout.GetBlockAt(Neighbor) == Arena ? 1 : 0;
		}
		return Inner - (LevelRoomCellsImpl::IsDoorCell(Layout, Cell) ? HexFaces::Num + 1 : 0);
	};
	Cells.StableSort([&Score](const FLevelCell& A, const FLevelCell& B) { return Score(A) > Score(B); });
	return Cells;
}

TArray<FLevelCell> LevelRoomCells::RankFree(const FLevelRoomLayout& Layout, const int32 Arena, FRandomStream& Random)
{
	TArray<FLevelCell> Spots = Rank(Layout, Arena, Random);
	Spots.RemoveAll([&Layout](const FLevelCell& Cell)
	{
		return Layout.Rewards.ContainsByPredicate([&Cell](const FLevelRewardSpot& Spot) { return Spot.Cell == Cell; })
			|| Layout.Mechanisms.ContainsByPredicate([&Cell](const FLevelMechanismSpot& Spot) { return Spot.Cell == Cell; });
	});
	return Spots;
}
