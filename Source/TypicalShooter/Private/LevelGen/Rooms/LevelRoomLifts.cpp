#include "LevelGen/Rooms/LevelRoomLifts.h"

namespace LevelRooms
{
	void AssignLifts(FLevelRoomLayout& Layout, const float Share)
	{
		FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomLifts")))));
		for (FLevelDoor& Door : Layout.Doors)
		{
			if (LevelCells::IsVertical(Door.Dir))
			{
				Door.bLift = Random.FRand() < Share;
			}
		}
	}
}
