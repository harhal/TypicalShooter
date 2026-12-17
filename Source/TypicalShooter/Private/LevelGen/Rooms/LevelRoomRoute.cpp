#include "LevelGen/Rooms/LevelRoomRoute.h"

#include "LevelGen/Rooms/LevelRoomGraph.h"

TArray<int32> LevelRooms::FindMainRoute(const FLevelRoomLayout& Layout)
{
	// Without the bypasses every free way passes all big arenas (LevelRooms R16), so the shortest one does.
	const auto CanPass = [](const FLevelDoor& Door) { return LevelRoomGraph::IsFreePassage(Door) && !Door.bBypass; };
	const TMap<int32, int32> ToExit = LevelRoomGraph::FindDistances(Layout, Layout.MainExit, CanPass);
	TArray<int32> Route;
	if (!ToExit.Contains(Layout.Entrance))
	{
		return Route;
	}
	Route.Add(Layout.Entrance);
	while (Route.Last() != Layout.MainExit)
	{
		const int32 Block = Route.Last();
		for (const int32 DoorIndex : Layout.GetDoorsOf(Block))
		{
			const FLevelDoor& Door = Layout.Doors[DoorIndex];
			const int32* Left = CanPass(Door) ? ToExit.Find(Door.GetOtherBlock(Block)) : nullptr;
			if (Left && *Left == ToExit[Block] - 1)
			{
				Route.Add(Door.GetOtherBlock(Block));
				break;
			}
		}
	}
	return Route;
}
