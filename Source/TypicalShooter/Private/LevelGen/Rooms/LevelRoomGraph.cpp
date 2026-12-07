#include "LevelGen/Rooms/LevelRoomGraph.h"

namespace LevelRoomGraph
{
	bool AnyConnection(const FLevelDoor& Door)
	{
		return Door.IsConnection();
	}

	bool IsFreePassage(const FLevelDoor& Door)
	{
		return Door.State == ELevelDoorState::Open || Door.State == ELevelDoorState::Unlocked || Door.State == ELevelDoorState::Arena;
	}

	TMap<int32, int32> FindDistances(const FLevelRoomLayout& Layout, const int32 Start, FCanPass CanPass, const int32 Excluded)
	{
		TMap<int32, int32> Distances;
		if (!Layout.Blocks.IsValidIndex(Start) || Start == Excluded)
		{
			return Distances;
		}
		Distances.Add(Start, 0);
		TArray<int32> Queue{Start};
		for (int32 Head = 0; Head < Queue.Num(); ++Head)
		{
			const int32 Block = Queue[Head];
			for (const int32 DoorIndex : Layout.GetDoorsOf(Block))
			{
				const FLevelDoor& Door = Layout.Doors[DoorIndex];
				const int32 Next = Door.GetOtherBlock(Block);
				if (Next != Excluded && !Distances.Contains(Next) && CanPass(Door))
				{
					Distances.Add(Next, Distances[Block] + 1);
					Queue.Add(Next);
				}
			}
		}
		return Distances;
	}
}
