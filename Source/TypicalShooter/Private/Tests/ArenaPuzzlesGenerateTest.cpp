// Tests for the arena puzzles in the generated layout (ArenaPuzzles R1, R4, R9): a puzzle per above-base reward,
// trigger slots on arena walls, mechanisms for PowerMechanisms puzzles.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"

namespace ArenaPuzzlesGenerateTest
{
	struct FCounts
	{
		int32 Puzzles = 0;
		int32 MechanismPuzzles = 0;
		int32 Timed = 0;
		int32 Triggers = 0;
	};

	FLevelRoomsParams MakeParams()
	{
		FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
		Params.BigArenaBonuses = FLevelArenaBonusChances(1.f, 1.f, 1.f);
		Params.SmallArenaBonuses = FLevelArenaBonusChances(1.f, 1.f, 1.f);
		return Params;
	}

	bool HasFaceDoor(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		const FLevelCell Other = LevelCells::GetNeighbor(Cell, Dir);
		return Layout.Doors.ContainsByPredicate([&](const FLevelDoor& Door)
		{
			return !LevelCells::IsVertical(Door.Dir) && ((Door.Cell == Cell && Door.Dir == Dir) || (Door.Cell == Other && Door.GetOtherCell() == Cell));
		});
	}

	/** Every above-base reward has exactly one puzzle of its arena; base rewards have none. */
	void CheckRewards(FAutomationTestBase& Test, const FLevelRoomLayout& Layout)
	{
		for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
		{
			const FLevelRewardSpot& Reward = Layout.Rewards[Index];
			const TArray<FLevelArenaPuzzle> Puzzles = Layout.Puzzles.FilterByPredicate([Index](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Reward == Index; });
			const bool bBase = Reward.Kind == ELevelRewardKind::Base;
			Test.TestEqual(FString::Printf(TEXT("Seed %d: reward %d puzzles"), Layout.Seed, Index), Puzzles.Num(), bBase ? 0 : 1);
			if (Puzzles.Num() == 1)
			{
				Test.TestEqual(FString::Printf(TEXT("Seed %d: puzzle of the reward's arena"), Layout.Seed), Puzzles[0].Arena, Reward.Arena);
				Test.TestTrue(FString::Printf(TEXT("Seed %d: an elevator puzzle has no boss"), Layout.Seed),
					Reward.Kind != ELevelRewardKind::Elevator || Puzzles[0].Spec.FollowUp != EArenaPuzzleFollowUp::Boss);
			}
		}
	}

	void CheckMechanisms(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const int32 Index, FCounts& Counts)
	{
		const FLevelArenaPuzzle& Puzzle = Layout.Puzzles[Index];
		++Counts.MechanismPuzzles;
		Test.TestTrue(FString::Printf(TEXT("Seed %d: mechanisms are the triggers, no slots"), Layout.Seed), Puzzle.Triggers.IsEmpty());
		const TArray<FLevelMechanismSpot> Mechanisms = Layout.Mechanisms.FilterByPredicate([Index](const FLevelMechanismSpot& Spot) { return Spot.Puzzle == Index; });
		Test.TestEqual(FString::Printf(TEXT("Seed %d: a mechanism per trigger"), Layout.Seed), Mechanisms.Num(), Puzzle.Spec.TriggerCount);
		Test.TestTrue(FString::Printf(TEXT("Seed %d: at least one mechanism"), Layout.Seed), Mechanisms.Num() >= 1);
		for (const FLevelMechanismSpot& Mechanism : Mechanisms)
		{
			Test.TestEqual(FString::Printf(TEXT("Seed %d: mechanism in the arena"), Layout.Seed), Layout.GetBlockAt(Mechanism.Cell), Puzzle.Arena);
		}
	}

	void CheckSlots(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const FLevelArenaPuzzle& Puzzle, TArray<FLevelTriggerSlot>& Used, FCounts& Counts)
	{
		const int32 Seed = Layout.Seed;
		Test.TestEqual(FString::Printf(TEXT("Seed %d: a slot per trigger"), Seed), Puzzle.Triggers.Num(), Puzzle.Spec.TriggerCount);
		Test.TestTrue(FString::Printf(TEXT("Seed %d: at least one trigger"), Seed), Puzzle.Triggers.Num() >= 1);
		for (const FLevelTriggerSlot& Slot : Puzzle.Triggers)
		{
			++Counts.Triggers;
			Test.TestEqual(FString::Printf(TEXT("Seed %d: slot in the arena"), Seed), Layout.GetBlockAt(Slot.Cell), Puzzle.Arena);
			Test.TestFalse(FString::Printf(TEXT("Seed %d: slot on a side face"), Seed), LevelCells::IsVertical(Slot.Dir));
			Test.TestNotEqual(FString::Printf(TEXT("Seed %d: slot against a wall"), Seed),
				Layout.GetBlockAt(LevelCells::GetNeighbor(Slot.Cell, Slot.Dir)), Puzzle.Arena);
			Test.TestFalse(FString::Printf(TEXT("Seed %d: no door on the slot's face"), Seed), HasFaceDoor(Layout, Slot.Cell, Slot.Dir));
			Test.TestFalse(FString::Printf(TEXT("Seed %d: slot used once"), Seed), Used.Contains(Slot));
			Used.Add(Slot);
		}
	}

	void CheckPuzzles(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, FCounts& Counts)
	{
		CheckRewards(Test, Layout);
		TArray<FLevelTriggerSlot> Used;
		for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
		{
			const FLevelArenaPuzzle& Puzzle = Layout.Puzzles[Index];
			++Counts.Puzzles;
			Counts.Timed += ArenaPuzzles::IsTimed(Puzzle.Spec.Kind) ? 1 : 0;
			if (ArenaPuzzles::GetTriggerKind(Puzzle.Spec.Kind) == EArenaTriggerKind::Mechanism)
			{
				CheckMechanisms(Test, Layout, Index, Counts);
			}
			else
			{
				CheckSlots(Test, Layout, Puzzle, Used, Counts);
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesGenerateTest, "TypicalShooter.ArenaPuzzles.Generate", LevelRoomsTest::Flags)
bool FArenaPuzzlesGenerateTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesGenerateTest;
	const FLevelRoomsParams Params = MakeParams();
	FCounts Counts;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
		{
			CheckPuzzles(*this, Layout, Counts);
		}
	}
	AddInfo(FString::Printf(TEXT("%d puzzles (%d with mechanisms, %d timed), %d trigger slots"),
		Counts.Puzzles, Counts.MechanismPuzzles, Counts.Timed, Counts.Triggers));
	TestTrue(TEXT("Puzzles with mechanisms, timed puzzles and trigger slots appear"),
		Counts.MechanismPuzzles > 0 && Counts.Timed > 0 && Counts.Triggers > 0);

	FLevelRoomLayout First, Second;
	if (TestTrue(TEXT("Generated twice"), LevelRooms::Generate(Params, 3, 10, First) && LevelRooms::Generate(Params, 3, 10, Second))
		&& TestEqual(TEXT("Same puzzle count"), First.Puzzles.Num(), Second.Puzzles.Num()))
	{
		for (int32 Index = 0; Index < First.Puzzles.Num(); ++Index)
		{
			TestTrue(TEXT("Same seed, same puzzle and slots"), First.Puzzles[Index].Spec.Kind == Second.Puzzles[Index].Spec.Kind
				&& First.Puzzles[Index].Triggers == Second.Puzzles[Index].Triggers);
		}
	}
	return true;
}

#endif
