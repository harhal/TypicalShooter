#include "LevelGen/Rooms/LevelRoomWalk.h"

namespace LevelRoomWalkImpl
{
	/** Opens by itself, a fight in it over. */
	bool IsPassable(const FLevelDoor& Door)
	{
		return Door.State == ELevelDoorState::Open || Door.State == ELevelDoorState::Unlocked || Door.State == ELevelDoorState::Arena;
	}

	/** The cells one walks to without a door between: beside it in its block and at the other end of its block's ramps. */
	TArray<FLevelCell> GetInside(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		TArray<FLevelCell> Next;
		const int32 Block = Layout.GetBlockAt(Cell);
		for (const FLevelCell& Neighbor : LevelCells::GetFaceNeighbors(Cell))
		{
			if (Layout.GetBlockAt(Neighbor) == Block)
			{
				Next.Add(Neighbor);
			}
		}
		for (const FLevelRamp& Ramp : Layout.Blocks[Block].Ramps)
		{
			const FLevelCell Top = LevelCells::GetNeighbor(LevelCells::GetNeighbor(Ramp.Cell, Ramp.Uphill), ELevelCellDir::Up);
			if (Ramp.Cell == Cell || Top == Cell)
			{
				Next.Add(Ramp.Cell == Cell ? Top : Ramp.Cell);
			}
		}
		return Next;
	}
}

TMap<FLevelCell, int32> LevelRoomWalk::GetSteps(const FLevelRoomLayout& Layout, const TArray<FLevelCell>& From)
{
	using namespace LevelRoomWalkImpl;
	TMultiMap<FLevelCell, FLevelCell> Doors;
	for (const FLevelDoor& Door : Layout.Doors)
	{
		if (IsPassable(Door))
		{
			Doors.Add(Door.Cell, Door.GetOtherCell());
			Doors.Add(Door.GetOtherCell(), Door.Cell);
		}
	}
	TMap<FLevelCell, int32> Steps;
	TArray<FLevelCell> Queue;
	const auto Reach = [&Steps, &Queue](const FLevelCell& Cell, const int32 Count)
	{
		if (!Steps.Contains(Cell))
		{
			Steps.Add(Cell, Count);
			Queue.Add(Cell);
		}
	};
	for (const FLevelCell& Cell : From)
	{
		Reach(Cell, 0);
	}
	for (int32 Index = 0; Index < Queue.Num(); ++Index)
	{
		const FLevelCell Cell = Queue[Index];
		const int32 Count = Steps[Cell] + 1;
		TArray<FLevelCell> Next = GetInside(Layout, Cell);
		Doors.MultiFind(Cell, Next);
		for (const FLevelCell& Each : Next)
		{
			Reach(Each, Count);
		}
	}
	return Steps;
}
