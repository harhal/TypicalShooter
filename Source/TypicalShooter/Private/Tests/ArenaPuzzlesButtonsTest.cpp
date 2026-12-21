// Tests for ArenaPuzzles R12: an arena has at most one button puzzle; another one rolled there takes targets or
// destructible objects instead, keeping its trigger count and whether it is timed.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleRoll.h"

namespace ArenaPuzzlesButtonsTest
{
	/** Every reward bonus on every arena, and only button puzzles rolled. */
	FLevelRoomsParams MakeButtonsOnlyParams(const EArenaPuzzleKind Kind)
	{
		FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
		Params.BigArenaBonuses = FLevelArenaBonusChances(1.f);
		Params.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
		Params.RewardRoomCount = {8, 8};
		Params.SideRewardRoomShare = 0.f; // reward rooms at arenas first
		Params.BonusElevatorCount = {8, 8};
		for (FArenaPuzzleChances* Chances : {&Params.Puzzles.UpgradedReward, &Params.Puzzles.RewardRoom, &Params.Puzzles.BonusElevator})
		{
			Chances->Kinds = {{Kind, 1.f}};
		}
		return Params;
	}

	int32 CountButtonPuzzles(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		return Layout.Puzzles.FilterByPredicate([Arena](const FLevelArenaPuzzle& Puzzle)
		{
			return Puzzle.Block == Arena && ArenaPuzzles::GetTriggerKind(Puzzle.Spec.Kind) == EArenaTriggerKind::Button;
		}).Num();
	}

	/** Returns the number of arenas with more than one puzzle (where a replacement had to happen). */
	int32 CheckLayout(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const bool bTimed)
	{
		int32 Crowded = 0;
		for (int32 Arena = 0; Arena < Layout.Blocks.Num(); ++Arena)
		{
			const int32 Puzzles = Layout.Puzzles.FilterByPredicate([Arena](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Block == Arena; }).Num();
			Crowded += Puzzles > 1 ? 1 : 0;
			Test.TestTrue(FString::Printf(TEXT("Seed %d arena %d: at most one button puzzle"), Layout.Seed, Arena),
				CountButtonPuzzles(Layout, Arena) <= 1);
		}
		for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
		{
			const EArenaTriggerKind Trigger = ArenaPuzzles::GetTriggerKind(Puzzle.Spec.Kind);
			Test.TestTrue(FString::Printf(TEXT("Seed %d: replaced by targets or destructibles"), Layout.Seed),
				Trigger == EArenaTriggerKind::Button || Trigger == EArenaTriggerKind::Target || Trigger == EArenaTriggerKind::Destructible);
			Test.TestEqual(FString::Printf(TEXT("Seed %d: timed stays timed"), Layout.Seed), ArenaPuzzles::IsTimed(Puzzle.Spec.Kind), bTimed);
			Test.TestTrue(FString::Printf(TEXT("Seed %d: at least one trigger"), Layout.Seed), Puzzle.Spec.TriggerCount >= 1);
		}
		return Crowded;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesButtonsTest, "TypicalShooter.ArenaPuzzles.OneButtonPuzzlePerArena", LevelRoomsTest::Flags)
bool FArenaPuzzlesButtonsTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesButtonsTest;
	for (const EArenaPuzzleKind Kind : {EArenaPuzzleKind::PressButton, EArenaPuzzleKind::PressAllButtons, EArenaPuzzleKind::PressAllButtonsTimed})
	{
		const FLevelRoomsParams Params = MakeButtonsOnlyParams(Kind);
		int32 Crowded = 0;
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
			{
				Crowded += CheckLayout(*this, Layout, ArenaPuzzles::IsTimed(Kind));
			}
		}
		TestTrue(TEXT("Some arenas got several puzzles"), Crowded > 0);
	}

	TestEqual(TEXT("Single button -> single target / destructible"),
		ArenaPuzzles::IsSingle(ArenaPuzzles::WithoutButtons(EArenaPuzzleKind::PressButton, 0)), true);
	TestNotEqual(TEXT("Variant picks differ"), ArenaPuzzles::WithoutButtons(EArenaPuzzleKind::PressButton, 0),
		ArenaPuzzles::WithoutButtons(EArenaPuzzleKind::PressButton, 1));
	TestEqual(TEXT("Not a button puzzle: unchanged"), ArenaPuzzles::WithoutButtons(EArenaPuzzleKind::HitTarget, 1), EArenaPuzzleKind::HitTarget);
	return true;
}

#endif
