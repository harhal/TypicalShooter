// Tests for the level's fixed bonus counts (LevelGenerationRules A6).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"

namespace LevelRoomsBonusesTest
{
	/** Bonus elevator counts of every seed that fits. */
	TArray<int32> CountElevators(const FLevelRoomsParams& Params)
	{
		TArray<int32> Counts;
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
			{
				Counts.Add(Layout.BonusElevators.Num());
			}
		}
		return Counts;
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
		const TArray<int32> Counts = CountElevators(Params);
		TestTrue(FString::Printf(TEXT("Count %d: seeds fit"), Wanted), Counts.Num() * 4 >= LevelRoomsTest::SeedCount * 3);
		// Fewer only where no arena has room for a shaft (A6): rare.
		const int32 Exact = Counts.FilterByPredicate([Wanted](const int32 Count) { return Count == Wanted; }).Num();
		AddInfo(FString::Printf(TEXT("Count %d: exact on %d of %d levels"), Wanted, Exact, Counts.Num()));
		TestTrue(FString::Printf(TEXT("Count %d: exact on nearly every level"), Wanted), Exact * 10 >= Counts.Num() * 9);
		TestFalse(FString::Printf(TEXT("Count %d: never more"), Wanted), Counts.ContainsByPredicate([Wanted](const int32 Count) { return Count > Wanted; }));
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

#endif
