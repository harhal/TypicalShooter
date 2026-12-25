// Shared helpers for layered level (rooms) tests.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomGraph.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/LevelRoomZones.h"
#include "LevelParamsTestDefaults.h"
#include "Misc/AutomationTest.h"

namespace LevelRoomsTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	constexpr int32 SeedCount = 40;

	/** Default params: no style heights, every arena one layer. Tall and two layer arenas (BiomeSettings R10a,
	 *  LevelGenerationRules A5) are checked by the suites that set them with SetHeights. */
	/** Every branch has its source and nothing is left to chance: an empty mechanism at a bypass, a puzzle for a reward. The
	 * shares between them are the business of the TileStates tests. */
	inline FLevelPowerParams MakeFixedPower()
	{
		FLevelPowerParams Power;
		Power.MainRouteShare = Power.RewardMechanismShare = Power.UnpoweredShare = 0.f;
		Power.BranchShare = Power.BypassMechanismShare = Power.EmptyShare = 1.f;
		return Power;
	}

	inline FLevelRoomsParams MakeParams()
	{
		FLevelRoomsParams Params = LevelParamsTest::Rooms();
		Params.Power = MakeFixedPower();
		return Params;
	}

	/** The big arenas' style heights, weight 1 each (FLevelRoomsParams::BigArenaHeights). */
	inline void SetHeights(FLevelRoomsParams& Params, const TArray<ELevelRoomHeight>& Heights)
	{
		Params.BigArenaHeights.Reset();
		for (const ELevelRoomHeight Height : Heights)
		{
			Params.BigArenaHeights.Add({Height, 1.f});
		}
	}

	/** Generate, then the cover over the structure alone (the builder places it after its other tiles, TileOccupancy R3). */
	inline bool GenerateWithCover(const FLevelRoomsParams& Params, const int32 Seed, const int32 MaxAttempts, FLevelRoomLayout& Layout)
	{
		if (!LevelRooms::Generate(Params, Seed, MaxAttempts, Layout))
		{
			return false;
		}
		LevelRooms::PlaceCover(Layout, Params.Cover);
		return true;
	}

	/** The plan step alone; false if it did not fit for this seed. */
	inline bool BuildPlan(const int32 Seed, const FLevelRoomsParams& Params, FLevelRoomLayout& Layout)
	{
		Layout = FLevelRoomLayout();
		Layout.Seed = Seed;
		FRandomStream Random(Seed);
		return LevelRooms::BuildPlan(Layout, Params, Random);
	}

	/** The plan and the working level, before it is made harder; false if the plan did not fit for this seed. */
	inline bool BuildWorking(const int32 Seed, const FLevelRoomsParams& Params, FLevelRoomLayout& Layout, FRandomStream& Random)
	{
		Layout = FLevelRoomLayout();
		Layout.Seed = Seed;
		Random.Initialize(Seed);
		if (!LevelRooms::BuildPlan(Layout, Params, Random))
		{
			return false;
		}
		LevelRooms::BuildWorkingLevel(Layout, Params, Random);
		return true;
	}

	/** The plan, arena rewards, doors and what powers them, in the generator's order; false if the plan did not fit for this seed. */
	inline bool BuildWithDoors(const int32 Seed, const FLevelRoomsParams& Params, FLevelRoomLayout& Layout)
	{
		Layout = FLevelRoomLayout();
		Layout.Seed = Seed;
		FRandomStream Random(Seed);
		if (!LevelRooms::BuildPlan(Layout, Params, Random))
		{
			return false;
		}
		LevelRooms::BuildWorkingLevel(Layout, Params, Random);
		LevelRooms::Complicate(Layout, Params, Random);
		return true;
	}

	/** Static prefabs the builder puts for Pieces: one each, a stack of Layers for a chamfer (ChamferKinds R4), none for a door (its own actor). */
	inline int32 CountPrefabs(const TArray<FLevelRoomPiece>& Pieces)
	{
		int32 Count = 0;
		for (const FLevelRoomPiece& Piece : Pieces)
		{
			Count += Piece.Kind == ELevelRoomPieceKind::Chamfer ? Piece.Layers : Piece.Kind == ELevelRoomPieceKind::Door ? 0 : 1;
		}
		return Count;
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
