// Shared helpers for layered level (rooms) tests.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomDoorStates.h"
#include "LevelGen/Rooms/LevelRoomGraph.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelRoomRewards.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/LevelRoomZones.h"
#include "Misc/AutomationTest.h"

namespace LevelRoomsTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	constexpr int32 SeedCount = 40;

	inline FLevelRoomsParams MakeParams()
	{
		return FLevelRoomsParams();
	}

	/** The plan step alone; false if it did not fit for this seed. */
	inline bool BuildPlan(const int32 Seed, const FLevelRoomsParams& Params, FLevelRoomLayout& Layout)
	{
		Layout = FLevelRoomLayout();
		Layout.Seed = Seed;
		FRandomStream Random(Seed);
		return LevelRooms::BuildPlan(Layout, Params, Random);
	}

	/** The plan, arena rewards, doors and puzzle triggers, in the generator's order; false if the plan did not fit for this seed. */
	inline bool BuildWithDoors(const int32 Seed, const FLevelRoomsParams& Params, FLevelRoomLayout& Layout)
	{
		Layout = FLevelRoomLayout();
		Layout.Seed = Seed;
		FRandomStream Random(Seed);
		if (!LevelRooms::BuildPlan(Layout, Params, Random))
		{
			return false;
		}
		LevelRooms::PlaceArenaRewards(Layout, Params, Random);
		LevelRooms::AssignDoors(Layout, Params, Random);
		LevelRooms::PlaceArenaPuzzleTriggers(Layout, Random);
		return true;
	}

	inline int32 CountKind(const FLevelRoomLayout& Layout, const ELevelRoomKind Kind)
	{
		return Layout.Blocks.FilterByPredicate([Kind](const FLevelBlock& Block) { return Block.Kind == Kind; }).Num();
	}

	/** Blocks reachable from the entrance through doors CanPass lets through, never entering Excluded. */
	inline bool Reaches(const FLevelRoomLayout& Layout, const int32 Target, LevelRoomGraph::FCanPass CanPass, const int32 Excluded = INDEX_NONE)
	{
		return LevelRoomGraph::FindDistances(Layout, Layout.Entrance, CanPass, Excluded).Contains(Target);
	}
}
