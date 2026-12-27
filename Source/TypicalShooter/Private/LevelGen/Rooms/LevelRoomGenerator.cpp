#include "LevelGen/Rooms/LevelRoomGenerator.h"

#include "TypicalShooter.h"
#include "LevelGen/Rooms/LevelRoomDoorStates.h"
#include "LevelGen/Rooms/LevelRoomPower.h"
#include "LevelGen/Rooms/LevelRoomRewards.h"
#include "LevelGen/Rooms/LevelRoomRoute.h"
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
		if (Params.bFinale)
		{
			if (!LevelRooms::BuildFinalePlan(Layout, Params, Random))
			{
				return false;
			}
			LevelRooms::RaiseTallRooms(Layout);
			return true;
		}
		if (!LevelRooms::BuildPlan(Layout, Params, Random))
		{
			UE_LOG(LogTypicalShooter, Verbose, TEXT("Room level seed %d: the plan does not fit"), Seed);
			return false;
		}
		LevelRooms::BuildWorkingLevel(Layout, Params, Random);
		LevelRooms::Complicate(Layout, Params, Random);
		if (!LevelRooms::PlaceShop(Layout, Params))
		{
			return false;
		}
		LevelRooms::RaiseTallRooms(Layout);
		LevelRooms::FindOverlooks(Layout);
		LevelRooms::PlaceGrates(Layout, Params.GrateShare);
		return true;
	}
}

namespace LevelRooms
{
	void BuildWorkingLevel(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
	{
		PlaceArenaRewards(Layout, Params, Random);
		AddPassages(Layout, Params, Random);
		Layout.MainRoute = FindMainRoute(Layout);
	}

	void Complicate(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
	{
		PlacePower(Layout, Params, Random);
		RemoveElements(Layout, Params, Random);
		UnpowerMechanisms(Layout, Params, Random);
		AddBrokenDoors(Layout, Params, Random);
	}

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
