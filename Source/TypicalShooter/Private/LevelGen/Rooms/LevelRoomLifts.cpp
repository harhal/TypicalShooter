#include "LevelGen/Rooms/LevelRoomLifts.h"

#include "LevelGen/LevelSeeds.h"

namespace LevelRooms
{
	void AssignLifts(FLevelRoomLayout& Layout, const float Share)
	{
		FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, TEXT("LevelRoomLifts"));
		for (FLevelDoor& Door : Layout.Doors)
		{
			if (LevelCells::IsVertical(Door.Dir))
			{
				Door.bLift = Random.FRand() < Share;
			}
		}
	}
}
