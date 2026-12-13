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

	/** Every reward room is a one cell dead end owned by an arena it touches, with its Secret reward inside. */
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
				Test.TestTrue(FString::Printf(TEXT("Seed %d: owned by an arena"), Seed),
					Layout.Blocks.IsValidIndex(Room.Owner) && Layout.Blocks[Room.Owner].IsArena());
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

#endif
