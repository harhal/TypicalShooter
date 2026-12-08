// Trigger slots of the arena puzzles (ArenaPuzzles R1): wall faces of the arena cells, chosen after the doors.

#include "LevelGen/Rooms/LevelRoomRewards.h"

namespace LevelRoomPuzzleTriggersImpl
{
	/** A cell to keep free of triggers if possible. */
	constexpr int32 BusyCellPenalty = 1000;

	bool HasFaceDoor(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		const FLevelCell Other = LevelCells::GetNeighbor(Cell, Dir);
		return Layout.Doors.ContainsByPredicate([&](const FLevelDoor& Door)
		{
			return !LevelCells::IsVertical(Door.Dir) && ((Door.Cell == Cell && Door.Dir == Dir) || (Door.Cell == Other && Door.GetOtherCell() == Cell));
		});
	}

	/** Faces of the arena's cells towards another block or outside, with no door on them, in random order. */
	TArray<FLevelTriggerSlot> CollectWalls(const FLevelRoomLayout& Layout, const int32 Arena, FRandomStream& Random)
	{
		TArray<FLevelTriggerSlot> Walls;
		for (const FLevelCell& Cell : Layout.Blocks[Arena].Cells)
		{
			for (int32 Index = 0; Index < HexFaces::Num; ++Index)
			{
				const ELevelCellDir Dir = LevelCells::FromIndex(Index);
				if (Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, Dir)) != Arena && !HasFaceDoor(Layout, Cell, Dir))
				{
					Walls.Add({Cell, Dir});
				}
			}
		}
		for (int32 Index = Walls.Num() - 1; Index > 0; --Index)
		{
			Walls.Swap(Index, Random.RandRange(0, Index));
		}
		return Walls;
	}

	/** Holds a reward, a mechanism or a door. */
	bool IsBusyCell(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		return Layout.HasDoorAt(Cell)
			|| Layout.Rewards.ContainsByPredicate([&Cell](const FLevelRewardSpot& Spot) { return Spot.Cell == Cell; })
			|| Layout.Mechanisms.ContainsByPredicate([&Cell](const FLevelMechanismSpot& Spot) { return Spot.Cell == Cell; });
	}

	/** Index of the best free wall: a quiet cell first, then the cell with the fewest triggers; ties by the shuffled order. */
	int32 PickWall(const FLevelRoomLayout& Layout, const TArray<FLevelTriggerSlot>& Walls, const TMap<FLevelCell, int32>& TriggersPerCell)
	{
		int32 Best = INDEX_NONE;
		int32 BestScore = MAX_int32;
		for (int32 Index = 0; Index < Walls.Num(); ++Index)
		{
			const FLevelCell& Cell = Walls[Index].Cell;
			const int32 Score = (IsBusyCell(Layout, Cell) ? BusyCellPenalty : 0) + TriggersPerCell.FindRef(Cell);
			if (Score < BestScore)
			{
				Best = Index;
				BestScore = Score;
			}
		}
		return Best;
	}

	void PlaceTriggers(FLevelRoomLayout& Layout, FLevelArenaPuzzle& Puzzle, TArray<FLevelTriggerSlot>& Used,
		TMap<FLevelCell, int32>& TriggersPerCell, FRandomStream& Random)
	{
		TArray<FLevelTriggerSlot> Walls = CollectWalls(Layout, Puzzle.Arena, Random);
		Walls.RemoveAll([&Used](const FLevelTriggerSlot& Slot) { return Used.Contains(Slot); });
		while (Puzzle.Triggers.Num() < Puzzle.Spec.TriggerCount)
		{
			const int32 Pick = PickWall(Layout, Walls, TriggersPerCell);
			if (Pick == INDEX_NONE)
			{
				break;
			}
			const FLevelTriggerSlot Slot = Walls[Pick];
			Walls.RemoveAt(Pick);
			Puzzle.Triggers.Add(Slot);
			Used.Add(Slot);
			++TriggersPerCell.FindOrAdd(Slot.Cell);
		}
		Puzzle.Spec.TriggerCount = Puzzle.Triggers.Num();
	}
}

void LevelRooms::PlaceArenaPuzzleTriggers(FLevelRoomLayout& Layout, FRandomStream& Random)
{
	TArray<FLevelTriggerSlot> Used;
	TMap<FLevelCell, int32> TriggersPerCell;
	for (FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
	{
		if (ArenaPuzzles::GetTriggerKind(Puzzle.Spec.Kind) != EArenaTriggerKind::Mechanism && Layout.Blocks.IsValidIndex(Puzzle.Arena))
		{
			LevelRoomPuzzleTriggersImpl::PlaceTriggers(Layout, Puzzle, Used, TriggersPerCell, Random);
		}
	}
}
