// Tests for the level's fixed bonus counts (LevelGenerationRules A6).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"

namespace LevelRoomsBonusesTest
{
	/** CountOf of every seed that fits. */
	TArray<int32> CountPerLevel(const FLevelRoomsParams& Params, const TFunctionRef<int32(const FLevelRoomLayout&)> CountOf)
	{
		TArray<int32> Counts;
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
			{
				Counts.Add(CountOf(Layout));
			}
		}
		return Counts;
	}

	TArray<int32> CountElevators(const FLevelRoomsParams& Params)
	{
		return CountPerLevel(Params, [](const FLevelRoomLayout& Layout) { return Layout.BonusElevators.Num(); });
	}

	int32 CountRewardRooms(const FLevelRoomLayout& Layout)
	{
		return Layout.Blocks.FilterByPredicate([](const FLevelBlock& Block) { return Block.Kind == ELevelRoomKind::Secret; }).Num();
	}

	/** Every level of Counts has exactly Wanted, but for a few short ones (no room, A6); never more. */
	void CheckExact(FAutomationTestBase& Test, const TArray<int32>& Counts, const int32 Wanted, const TCHAR* What)
	{
		Test.TestTrue(FString::Printf(TEXT("%s %d: seeds fit"), What, Wanted), Counts.Num() * 4 >= LevelRoomsTest::SeedCount * 3);
		const int32 Exact = Counts.FilterByPredicate([Wanted](const int32 Count) { return Count == Wanted; }).Num();
		Test.AddInfo(FString::Printf(TEXT("%s %d: exact on %d of %d levels"), What, Wanted, Exact, Counts.Num()));
		Test.TestTrue(FString::Printf(TEXT("%s %d: exact on nearly every level"), What, Wanted), Exact * 10 >= Counts.Num() * 9);
		Test.TestFalse(FString::Printf(TEXT("%s %d: never more"), What, Wanted),
			Counts.ContainsByPredicate([Wanted](const int32 Count) { return Count > Wanted; }));
	}

	/** Every reward room is a one cell dead end owned by a block (its host, checked by SideRooms), with its Secret reward
	 *  inside. */
	void CheckRewardRooms(FAutomationTestBase& Test, const FLevelRoomsParams& Params)
	{
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
			{
				continue;
			}
			for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
			{
				const FLevelBlock& Room = Layout.Blocks[Block];
				if (Room.Kind != ELevelRoomKind::Secret)
				{
					continue;
				}
				Test.TestEqual(FString::Printf(TEXT("Seed %d: one cell"), Seed), Room.Cells.Num(), 1);
				Test.TestTrue(FString::Printf(TEXT("Seed %d: owned by a block"), Seed), Layout.Blocks.IsValidIndex(Room.Owner));
				Test.TestTrue(FString::Printf(TEXT("Seed %d: its reward inside"), Seed), Layout.Rewards.ContainsByPredicate(
					[&Room](const FLevelRewardSpot& Spot) { return Spot.Kind == ELevelRewardKind::Secret && Spot.Cell == Room.Cells[0]; }));
			}
		}
	}

	/** Every elevator stands at an arena of its own, owned by it. */
	void CheckOwners(FAutomationTestBase& Test, const FLevelRoomsParams& Params)
	{
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
			{
				continue;
			}
			TSet<int32> Arenas;
			for (const FLevelBonusElevator& Elevator : Layout.BonusElevators)
			{
				Test.TestTrue(FString::Printf(TEXT("Seed %d: at an arena"), Seed), Layout.Blocks[Elevator.Arena].IsArena());
				Test.TestEqual(FString::Printf(TEXT("Seed %d: owned by its arena"), Seed), Layout.Blocks[Elevator.Block].Owner, Elevator.Arena);
				bool bAlready = false;
				Arenas.Add(Elevator.Arena, &bAlready);
				Test.TestFalse(FString::Printf(TEXT("Seed %d: one elevator per arena"), Seed), bAlready);
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsBonusesElevatorCountTest, "TypicalShooter.LevelRooms.Bonuses.ElevatorCount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLevelRoomsBonusesElevatorCountTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsBonusesTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	TestTrue(TEXT("Default count is 1-2"), Params.BonusElevatorCount.Min == 1 && Params.BonusElevatorCount.Max == 2);

	for (const int32 Wanted : {0, 1, 2})
	{
		Params.BonusElevatorCount = {Wanted, Wanted};
		CheckExact(*this, CountElevators(Params), Wanted, TEXT("Elevators"));
	}

	Params.BonusElevatorCount = {1, 2};
	const TArray<int32> Mixed = CountElevators(Params);
	TestTrue(TEXT("1-2: one elevator on some levels"), Mixed.Contains(1));
	TestTrue(TEXT("1-2: two elevators on some levels"), Mixed.Contains(2));
	TestFalse(TEXT("1-2: never outside the range"), Mixed.ContainsByPredicate([](const int32 Count) { return Count < 1 || Count > 2; }));
	CheckOwners(*this, Params);

	// More than the arenas can take: as many as fit, the level still generates.
	Params.BonusElevatorCount = {20, 20};
	const TArray<int32> Many = CountElevators(Params);
	const int32 ArenaCount = Params.ArenaCount + Params.SmallArenaCount;
	TestTrue(TEXT("Too many: seeds still fit"), Many.Num() * 4 >= LevelRoomsTest::SeedCount * 3);
	TestFalse(TEXT("Too many: at most one per arena"), Many.ContainsByPredicate([ArenaCount](const int32 Count) { return Count > ArenaCount; }));
	TestTrue(TEXT("Too many: some levels get one at most arenas"), Many.ContainsByPredicate([ArenaCount](const int32 Count) { return Count >= ArenaCount - 1; }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsBonusesRewardRoomCountTest, "TypicalShooter.LevelRooms.Bonuses.RewardRoomCount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLevelRoomsBonusesRewardRoomCountTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsBonusesTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	TestTrue(TEXT("Default count is 2-3"), Params.RewardRoomCount.Min == 2 && Params.RewardRoomCount.Max == 3);

	for (const int32 Wanted : {0, 2, 3})
	{
		Params.RewardRoomCount = {Wanted, Wanted};
		CheckExact(*this, CountPerLevel(Params, CountRewardRooms), Wanted, TEXT("Reward rooms"));
	}

	// More than one per arena: arenas take turns; the level still generates, never more than asked.
	Params.RewardRoomCount = {6, 6};
	const TArray<int32> Many = CountPerLevel(Params, CountRewardRooms);
	TestTrue(TEXT("Many: seeds still fit"), Many.Num() * 4 >= LevelRoomsTest::SeedCount * 3);
	TestFalse(TEXT("Many: never more"), Many.ContainsByPredicate([](const int32 Count) { return Count > 6; }));
	const int32 ArenaCount = Params.ArenaCount + Params.SmallArenaCount;
	TestTrue(TEXT("Many: more rooms than arenas on some levels"), Many.ContainsByPredicate([ArenaCount](const int32 Count) { return Count > ArenaCount; }));

	Params.RewardRoomCount = {2, 3};
	const TArray<int32> Mixed = CountPerLevel(Params, CountRewardRooms);
	TestTrue(TEXT("2-3: two rooms on some levels"), Mixed.Contains(2));
	TestTrue(TEXT("2-3: three rooms on some levels"), Mixed.Contains(3));
	CheckRewardRooms(*this, Params);
	return true;
}

namespace LevelRoomsBonusesTest
{
	struct FHostCounts
	{
		int32 Arena = 0;
		int32 Corridor = 0;
		int32 Normal = 0;
	};

	/** A reward room's host, its door, reward, puzzle and mechanisms all belong together (A6, A7). */
	void CheckSideRoom(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const int32 Room, FHostCounts& Hosts)
	{
		const int32 Seed = Layout.Seed;
		const FLevelBlock& Block = Layout.Blocks[Room];
		const int32 Host = Block.Owner;
		if (!Test.TestTrue(FString::Printf(TEXT("Seed %d: a host"), Seed), Layout.Blocks.IsValidIndex(Host)))
		{
			return;
		}
		const ELevelRoomKind Kind = Layout.Blocks[Host].Kind;
		Hosts.Arena += Layout.Blocks[Host].IsArena() ? 1 : 0;
		Hosts.Corridor += Kind == ELevelRoomKind::Corridor ? 1 : 0;
		Hosts.Normal += Kind == ELevelRoomKind::Normal ? 1 : 0;
		Test.TestTrue(FString::Printf(TEXT("Seed %d: host is an arena, a corridor or a normal room"), Seed),
			Layout.Blocks[Host].IsArena() || Kind == ELevelRoomKind::Corridor || Kind == ELevelRoomKind::Normal);
		const TArray<int32> Doors = Layout.GetDoorsOf(Room);
		Test.TestTrue(FString::Printf(TEXT("Seed %d: one door, to its host"), Seed), Doors.Num() == 1 && Layout.FindDoor(Room, Host) == Doors[0]);
		const int32 Reward = Layout.Rewards.IndexOfByPredicate([&Block](const FLevelRewardSpot& Spot) { return Spot.Cell == Block.Cells[0]; });
		if (!Test.TestTrue(FString::Printf(TEXT("Seed %d: its reward"), Seed), Reward != INDEX_NONE))
		{
			return;
		}
		Test.TestEqual(FString::Printf(TEXT("Seed %d: the reward belongs to the host"), Seed), Layout.Rewards[Reward].Block, Host);
		const int32 Puzzle = Layout.Puzzles.IndexOfByPredicate([Reward](const FLevelArenaPuzzle& Spot) { return Spot.Reward == Reward; });
		if (!Test.TestTrue(FString::Printf(TEXT("Seed %d: its puzzle"), Seed), Puzzle != INDEX_NONE))
		{
			return;
		}
		Test.TestEqual(FString::Printf(TEXT("Seed %d: the puzzle belongs to the host"), Seed), Layout.Puzzles[Puzzle].Block, Host);
		for (const FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
		{
			if (Mechanism.Puzzle == Puzzle)
			{
				Test.TestEqual(FString::Printf(TEXT("Seed %d: mechanisms in the host"), Seed), Layout.GetBlockAt(Mechanism.Cell), Host);
			}
		}
	}

	FHostCounts CheckSideRooms(FAutomationTestBase& Test, const FLevelRoomsParams& Params)
	{
		FHostCounts Hosts;
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
			{
				continue;
			}
			for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
			{
				if (Layout.Blocks[Block].Kind == ELevelRoomKind::Secret)
				{
					CheckSideRoom(Test, Layout, Block, Hosts);
				}
			}
		}
		return Hosts;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsBonusesSideRoomsTest, "TypicalShooter.LevelRooms.Bonuses.SideRooms",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLevelRoomsBonusesSideRoomsTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsBonusesTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	TestTrue(TEXT("Default: some reward rooms off corridors"), Params.SideRewardRoomShare > 0.f && Params.SideRewardRoomShare < 1.f);

	const FHostCounts Mixed = CheckSideRooms(*this, Params);
	AddInfo(FString::Printf(TEXT("Hosts: %d arenas, %d corridors, %d normal rooms"), Mixed.Arena, Mixed.Corridor, Mixed.Normal));
	// No normal rooms any more (BiomeSettings R10): reward rooms leave arenas and corridors.
	TestTrue(TEXT("Default: rooms at arenas and corridors"), Mixed.Arena > 0 && Mixed.Corridor > 0);
	TestEqual(TEXT("... never at a normal room"), Mixed.Normal, 0);

	// Share 0: off corridors only where the arenas have no room left.
	Params.SideRewardRoomShare = 0.f;
	const FHostCounts Arenas = CheckSideRooms(*this, Params);
	TestTrue(TEXT("Share 0: nearly all at arenas"), Arenas.Arena * 10 >= (Arenas.Arena + Arenas.Corridor + Arenas.Normal) * 9);

	Params.SideRewardRoomShare = 1.f;
	const FHostCounts Sides = CheckSideRooms(*this, Params);
	TestTrue(TEXT("Share 1: nearly all off corridors"), (Sides.Corridor + Sides.Normal) * 10 >= (Sides.Arena + Sides.Corridor + Sides.Normal) * 9);
	return true;
}

#endif
