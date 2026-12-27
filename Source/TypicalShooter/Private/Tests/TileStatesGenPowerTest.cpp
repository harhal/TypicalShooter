// Tests for the steps that make a working level harder (TileStates R27-R30, R33, R35): sources on the branches, elements taken
// out, mechanisms without power; the main route only gets mechanisms that keep its doors open.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRewardRarity.h"
#include "LevelGen/Rooms/LevelRoomPower.h"

namespace TileStatesGenPowerTest
{
	FLevelRoomsParams MakeParams()
	{
		FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
		Params.BypassCount = 2;
		Params.BigArenaBonuses = Params.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
		return Params;
	}

	bool IsOnRoute(const FLevelRoomLayout& Layout, const FLevelMechanismSpot& Spot)
	{
		return Spot.Puzzle == INDEX_NONE && Layout.Doors[Spot.Door].bHeldOpen;
	}

	TArray<int32> FindMechanisms(const FLevelRoomLayout& Layout, const bool bRoute)
	{
		TArray<int32> Found;
		for (int32 Index = 0; Index < Layout.Mechanisms.Num(); ++Index)
		{
			if (Layout.Mechanisms[Index].Puzzle == INDEX_NONE && IsOnRoute(Layout, Layout.Mechanisms[Index]) == bRoute)
			{
				Found.Add(Index);
			}
		}
		return Found;
	}

	/** Calls Check(Layout, Random, What) on the working level of every seed that fits. */
	void ForEachWorking(const FLevelRoomsParams& Params, TFunctionRef<void(FLevelRoomLayout&, FRandomStream&, const FString&)> Check)
	{
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			FLevelRoomLayout Layout;
			FRandomStream Random;
			if (LevelRoomsTest::BuildWorking(Seed, Params, Layout, Random))
			{
				Check(Layout, Random, FString::Printf(TEXT("Seed %d: "), Seed));
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesGenPowerSourcesTest, "TypicalShooter.TileStates.Gen.Power.Sources", LevelRoomsTest::Flags)
bool FTileStatesGenPowerSourcesTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesGenPowerTest;
	FLevelRoomsParams Params = MakeParams();
	Params.Power.MainRouteShare = 1.f;
	Params.Power.BypassMechanismShare = Params.Power.RewardMechanismShare = 0.5f;
	int32 Route = 0, ByMechanism = 0, ByPuzzle = 0;
	ForEachWorking(Params, [&](FLevelRoomLayout& Layout, FRandomStream& Random, const FString& What)
	{
		LevelRooms::PlacePower(Layout, Params, Random);
		for (const int32 Index : FindMechanisms(Layout, true))
		{
			const FLevelMechanismSpot& Spot = Layout.Mechanisms[Index];
			const FLevelDoor& Door = Layout.Doors[Spot.Door];
			const int32 Behind = Layout.MainRoute.Find(Layout.GetBlockAt(Spot.Cell));
			const int32 Before = Layout.MainRoute.Find(Door.GetOtherBlock(Layout.GetBlockAt(Spot.Cell)));
			TestTrue(What + TEXT("a route mechanism stands behind its door"), Before != INDEX_NONE && Behind == Before + 1);
			TestTrue(What + TEXT("with its element"), Spot.bHolds);
			++Route;
		}
		for (int32 Index = 0; Index < Layout.Doors.Num(); ++Index)
		{
			if (!Layout.Doors[Index].bBypass)
			{
				continue;
			}
			const int32 Mechanisms = Layout.Mechanisms.FilterByPredicate([Index](const FLevelMechanismSpot& Spot) { return Spot.Door == Index; }).Num();
			const int32 Puzzles = Layout.Puzzles.FilterByPredicate([Index](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Door == Index; }).Num();
			TestEqual(What + TEXT("a bypass has one source"), Mechanisms + Puzzles, 1);
			TestEqual(What + TEXT("... and awaits it"), Layout.Doors[Index].State, ELevelDoorState::Mechanism);
			ByMechanism += Mechanisms;
			ByPuzzle += Puzzles;
		}
		for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
		{
			const FLevelRewardSpot& Reward = Layout.Rewards[Index];
			const int32 Door = Layout.FindDoor(Layout.GetBlockAt(Reward.Cell), Reward.Block);
			const int32 Mechanisms = Layout.Mechanisms.FilterByPredicate([Door](const FLevelMechanismSpot& Spot) { return Door != INDEX_NONE && Spot.Door == Door; }).Num();
			const int32 Puzzles = Layout.Puzzles.FilterByPredicate([Index](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Reward == Index; }).Num();
			TestEqual(What + TEXT("a reward above the base has one source"), Mechanisms + Puzzles,
				Reward.Kind == ELevelRewardKind::Base || Reward.Kind == ELevelRewardKind::Boss ? 0 : 1);
			TestTrue(What + TEXT("an upgraded reward takes a puzzle"), Reward.Kind != ELevelRewardKind::Upgraded || Puzzles == 1);
		}
		for (const FLevelMechanismSpot& Spot : Layout.Mechanisms)
		{
			TestTrue(What + TEXT("every mechanism but a puzzle's trigger holds its element"), Spot.bHolds == (Spot.Puzzle == INDEX_NONE));
			TestTrue(What + TEXT("... and stands at its door"), Spot.Puzzle != INDEX_NONE || Layout.Doors[Spot.Door].Joins(Layout.GetBlockAt(Spot.Cell)));
		}
		TestTrue(What + TEXT("the main route stays free"), LevelRoomsTest::Reaches(Layout, Layout.MainExit, LevelRoomGraph::IsFreePassage));
	});
	TestTrue(TEXT("Every kind of source seen"), Route > 0 && ByMechanism > 0 && ByPuzzle > 0);

	Params.Power.MainRouteShare = Params.Power.BranchShare = 0.f;
	ForEachWorking(Params, [&](FLevelRoomLayout& Layout, FRandomStream& Random, const FString& What)
	{
		LevelRooms::PlacePower(Layout, Params, Random);
		TestTrue(What + TEXT("no shares: the level still works"), Layout.Mechanisms.IsEmpty() && Layout.Puzzles.IsEmpty());
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesGenPowerStepsTest, "TypicalShooter.TileStates.Gen.Power.Steps", LevelRoomsTest::Flags)
bool FTileStatesGenPowerStepsTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesGenPowerTest;
	FLevelRoomsParams Params = MakeParams();
	Params.Power.MainRouteShare = Params.Power.RewardMechanismShare = 1.f;
	Params.Power.EmptyShare = Params.Power.UnpoweredShare = 0.5f;
	int32 Empty = 0, Full = 0, Unpowered = 0, Powered = 0;
	ForEachWorking(Params, [&](FLevelRoomLayout& Layout, FRandomStream& Random, const FString& What)
	{
		LevelRooms::PlacePower(Layout, Params, Random);
		const int32 Puzzles = Layout.Puzzles.Num();
		LevelRooms::RemoveElements(Layout, Params, Random);
		LevelRooms::UnpowerMechanisms(Layout, Params, Random);
		for (const int32 Index : FindMechanisms(Layout, true))
		{
			TestTrue(What + TEXT("the main route keeps its elements and power"), Layout.Mechanisms[Index].bHolds && Layout.Mechanisms[Index].PoweredBy == INDEX_NONE);
		}
		int32 Added = 0;
		for (const int32 Index : FindMechanisms(Layout, false))
		{
			const FLevelMechanismSpot& Spot = Layout.Mechanisms[Index];
			(Spot.bHolds ? Full : Empty) += 1;
			(Spot.PoweredBy == INDEX_NONE ? Powered : Unpowered) += 1;
			if (Spot.PoweredBy != INDEX_NONE && TestTrue(What + TEXT("a puzzle of its own"), Layout.Puzzles.IsValidIndex(Spot.PoweredBy) && Spot.PoweredBy >= Puzzles))
			{
				++Added;
				const FLevelArenaPuzzle& Puzzle = Layout.Puzzles[Spot.PoweredBy];
				TestEqual(What + TEXT("... in the mechanism's block"), Puzzle.Block, Layout.GetBlockAt(Spot.Cell));
				TestTrue(What + TEXT("... that opens nothing else"), Puzzle.Reward == INDEX_NONE && Puzzle.Door == INDEX_NONE);
				TestTrue(What + TEXT("... without mechanisms"), ArenaPuzzles::GetTriggerKind(Puzzle.Spec.Kind) != EArenaTriggerKind::Mechanism);
			}
		}
		TestEqual(What + TEXT("a puzzle per mechanism without power"), Layout.Puzzles.Num(), Puzzles + Added);
	});
	TestTrue(TEXT("Every combination seen"), Empty > 0 && Full > 0 && Unpowered > 0 && Powered > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesGenPowerRarityTest, "TypicalShooter.TileStates.Gen.Power.Rarity", LevelRoomsTest::Flags)
bool FTileStatesGenPowerRarityTest::RunTest(const FString& Parameters)
{
	// Entrance - corridor - reward room behind a wall with a mechanism.
	FLevelRoomLayout Layout;
	Layout.AddBlock(ELevelRoomKind::Entrance, {FLevelCell(0, 0, 0)}, 0);
	Layout.AddBlock(ELevelRoomKind::Corridor, {FLevelCell(1, 0, 0)}, 0);
	Layout.AddBlock(ELevelRoomKind::RewardRoom, {FLevelCell(2, 0, 0)}, 0);
	Layout.Entrance = 0;
	LevelRooms::AddDoor(Layout, FLevelCell(0, 0, 0), ELevelCellDir::Right, ELevelDoorState::Open);
	const int32 Wall = LevelRooms::AddDoor(Layout, FLevelCell(1, 0, 0), ELevelCellDir::Right, ELevelDoorState::RewardRoomWall);
	Layout.Rewards = {{FLevelCell(2, 0, 0), 1, ELevelRewardKind::RewardRoom}};
	const FLevelRoomsParams Params = LevelParamsTest::Rooms();
	auto GetQuality = [&Layout, &Params]()
	{
		LevelRewardRarity::Apply(Layout, Params);
		return Layout.Rewards[0].Quality - Params.BigArenaQuality;
	};
	if (!TestTrue(TEXT("The wall"), Wall != INDEX_NONE))
	{
		return false;
	}
	TestEqual(TEXT("No source: shot through"), GetQuality(), 1);
	FLevelMechanismSpot& Mechanism = Layout.Mechanisms.AddDefaulted_GetRef();
	Mechanism.Cell = FLevelCell(1, 0, 0);
	Mechanism.Door = Wall;
	Mechanism.Effort = 3;
	TestEqual(TEXT("An empty mechanism: bring the element"), GetQuality(), 3);
	Layout.Puzzles.AddDefaulted_GetRef().Block = 1;
	Mechanism.PoweredBy = 0;
	TestEqual(TEXT("Without power: the puzzle first"), GetQuality(), 4);
	Mechanism.bHolds = true;
	TestEqual(TEXT("Full: powers as it is, with or without power"), GetQuality(), 0);

	Layout.Mechanisms.Reset();
	Layout.Doors[Wall].State = ELevelDoorState::Mechanism;
	Layout.Puzzles[0].Door = Wall;
	TestEqual(TEXT("A door with a puzzle"), GetQuality(), 1);
	return true;
}

#endif
