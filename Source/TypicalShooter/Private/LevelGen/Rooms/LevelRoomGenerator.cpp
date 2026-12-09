#include "LevelGen/Rooms/LevelRoomGenerator.h"

#include "TypicalShooter.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomDoorStates.h"
#include "LevelGen/Rooms/LevelRoomLifts.h"
#include "LevelGen/Rooms/LevelRoomRewards.h"
#include "LevelGen/Rooms/LevelRoomShop.h"
#include "LevelGen/Rooms/LevelRoomVertical.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/LevelRoomZones.h"

namespace LevelRoomGeneratorImpl
{
	bool TryGenerate(const FLevelRoomsParams& Params, const int32 Seed, FLevelRoomLayout& Layout)
	{
		Layout = FLevelRoomLayout();
		Layout.Seed = Seed;
		FRandomStream Random(Seed);
		if (!LevelRooms::BuildPlan(Layout, Params, Random))
		{
			UE_LOG(LogTypicalShooter, Verbose, TEXT("Room level seed %d: the plan does not fit"), Seed);
			return false;
		}
		LevelRooms::PlaceArenaRewards(Layout, Params, Random);
		LevelRooms::AssignDoors(Layout, Params, Random);
		LevelRooms::PlaceArenaPuzzleTriggers(Layout, Random);
		if (!LevelRooms::PlaceShop(Layout, Params))
		{
			return false;
		}
		LevelRooms::RaiseTallRooms(Layout, Params.TallRoomChance);
		LevelRooms::FindOverlooks(Layout);
		LevelRooms::PlaceGrates(Layout, Params.GrateShare);
		LevelRooms::AssignLifts(Layout, Params.LiftShare);
		LevelRooms::PlaceCover(Layout, Params.Cover);
		return true;
	}
}

namespace LevelRooms
{
	bool Generate(const FLevelRoomsParams& Params, const int32 Seed, const int32 MaxAttempts, FLevelRoomLayout& OutLayout, int32* OutAttempts)
	{
		for (int32 Attempt = 0; Attempt < MaxAttempts; ++Attempt)
		{
			if (OutAttempts)
			{
				*OutAttempts = Attempt + 1;
			}
			if (LevelRoomGeneratorImpl::TryGenerate(Params, Seed + Attempt, OutLayout))
			{
				return true;
			}
		}
		UE_LOG(LogTypicalShooter, Error, TEXT("Room level generation failed: no layout for seeds %d..%d (radius %d, %d layers, %d arenas)"),
			Seed, Seed + MaxAttempts - 1, Params.Radius, Params.LayerCount, Params.ArenaCount);
		return false;
	}
}
