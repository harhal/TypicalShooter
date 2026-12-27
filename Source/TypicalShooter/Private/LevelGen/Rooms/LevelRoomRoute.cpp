#include "LevelGen/Rooms/LevelRoomRoute.h"

#include "LevelGen/Rooms/LevelRoomGraph.h"

TArray<int32> LevelRooms::FindMainRoute(const FLevelRoomLayout& Layout)
{
	// Without the bypasses every free way passes all big arenas (LevelRooms R16), so the shortest one does.
	const auto CanPass = [](const FLevelDoor& Door) { return LevelRoomGraph::IsFreePassage(Door) && !Door.bBypass; };
	const TMap<int32, int32> ToBoss = LevelRoomGraph::FindDistances(Layout, Layout.BossArena, CanPass);
	TArray<int32> Route;
	if (!ToBoss.Contains(Layout.Entrance))
	{
		return Route;
	}
	Route.Add(Layout.Entrance);
	while (Route.Last() != Layout.BossArena)
	{
		const int32 Block = Route.Last();
		for (const int32 DoorIndex : Layout.GetDoorsOf(Block))
		{
			const FLevelDoor& Door = Layout.Doors[DoorIndex];
			const int32* Left = CanPass(Door) ? ToBoss.Find(Door.GetOtherBlock(Block)) : nullptr;
			if (Left && *Left == ToBoss[Block] - 1)
			{
				Route.Add(Door.GetOtherBlock(Block));
				break;
			}
		}
	}
	return Route;
}
