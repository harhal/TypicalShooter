// Tests for the arena puzzles in the generated layout (ArenaPuzzles R1, R4, R9): a puzzle per above-base reward,
// rolled trigger counts (placed by the builder), mechanisms for PowerMechanisms puzzles.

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
		Params.BigArenaBonuses = FLevelArenaBonusChances(1.f);
		Params.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
		Params.RewardRoomCount = {8, 8};
		Params.SideRewardRoomShare = 0.f; // reward rooms at arenas first
		Params.BonusElevatorCount = {8, 8};
		return Params;
	}

	/** Every above-base reward has exactly one puzzle of its arena; base rewards and the boss's have none. */
	void CheckRewards(FAutomationTestBase& Test, const FLevelRoomLayout& Layout)
	{
		for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
		{
			const FLevelRewardSpot& Reward = Layout.Rewards[Index];
			const TArray<FLevelArenaPuzzle> Puzzles = Layout.Puzzles.FilterByPredicate([Index](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Reward == Index; });
			const bool bBase = Reward.Kind == ELevelRewardKind::Base || Reward.Kind == ELevelRewardKind::Boss;
			Test.TestEqual(FString::Printf(TEXT("Seed %d: reward %d puzzles"), Layout.Seed, Index), Puzzles.Num(), bBase ? 0 : 1);
			if (Puzzles.Num() == 1)
			{
				Test.TestEqual(FString::Printf(TEXT("Seed %d: puzzle of the reward's arena"), Layout.Seed), Puzzles[0].Block, Reward.Block);
				Test.TestTrue(FString::Printf(TEXT("Seed %d: an elevator puzzle has no boss"), Layout.Seed),
					Reward.Kind != ELevelRewardKind::Elevator || Puzzles[0].Spec.FollowUp != EArenaPuzzleFollowUp::Boss);
			}
		}
	}

	void CheckMechanisms(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const int32 Index, FCounts& Counts)
	{
		const FLevelArenaPuzzle& Puzzle = Layout.Puzzles[Index];
		++Counts.MechanismPuzzles;
		const TArray<FLevelMechanismSpot> Mechanisms = Layout.Mechanisms.FilterByPredicate([Index](const FLevelMechanismSpot& Spot) { return Spot.Puzzle == Index; });
		Test.TestEqual(FString::Printf(TEXT("Seed %d: a mechanism per trigger"), Layout.Seed), Mechanisms.Num(), Puzzle.Spec.TriggerCount);
		Test.TestTrue(FString::Printf(TEXT("Seed %d: at least one mechanism"), Layout.Seed), Mechanisms.Num() >= 1);
		for (const FLevelMechanismSpot& Mechanism : Mechanisms)
		{
			Test.TestEqual(FString::Printf(TEXT("Seed %d: mechanism in the arena"), Layout.Seed), Layout.GetBlockAt(Mechanism.Cell), Puzzle.Block);
		}
	}

	/** The rolled triggers; the builder places them into tile slots (PuzzleSlots R7). */
	void CheckTriggers(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const FLevelArenaPuzzle& Puzzle, FCounts& Counts)
	{
		Test.TestTrue(FString::Printf(TEXT("Seed %d: at least one trigger"), Layout.Seed), Puzzle.Spec.TriggerCount >= 1);
		Counts.Triggers += Puzzle.Spec.TriggerCount;
	}

	void CheckPuzzles(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, FCounts& Counts)
	{
		CheckRewards(Test, Layout);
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
				CheckTriggers(Test, Layout, Puzzle, Counts);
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
	AddInfo(FString::Printf(TEXT("%d puzzles (%d with mechanisms, %d timed), %d triggers"),
		Counts.Puzzles, Counts.MechanismPuzzles, Counts.Timed, Counts.Triggers));
	TestTrue(TEXT("Puzzles with mechanisms, timed puzzles and triggers appear"),
		Counts.MechanismPuzzles > 0 && Counts.Timed > 0 && Counts.Triggers > 0);

	FLevelRoomLayout First, Second;
	if (TestTrue(TEXT("Generated twice"), LevelRooms::Generate(Params, 3, 10, First) && LevelRooms::Generate(Params, 3, 10, Second))
		&& TestEqual(TEXT("Same puzzle count"), First.Puzzles.Num(), Second.Puzzles.Num()))
	{
		for (int32 Index = 0; Index < First.Puzzles.Num(); ++Index)
		{
			TestTrue(TEXT("Same seed, same puzzle"), First.Puzzles[Index].Spec.Kind == Second.Puzzles[Index].Spec.Kind
				&& First.Puzzles[Index].Spec.TriggerCount == Second.Puzzles[Index].Spec.TriggerCount);
		}
	}
	return true;
}

#endif
