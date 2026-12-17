// Tests for the rewards' rarity by effort (TileStates R12, R14): the numbers come from the prefabs the level picked.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelTileTestActors.h"
#include "PuzzleSlotsTestDecor.h"
#include "RunBuildTestFixture.h"
#include "ShootingTestFixture.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesRarityTest, "TypicalShooter.TileStates.Rarity", ShootingTest::Flags)
bool FTileStatesRarityTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	PuzzleSlotsTestDecor::AddSlotDecor(*Biome);
	for (const ULevelRoomStyle* Style : LevelBiomeTest::GetStyles(*Biome))
	{
		LevelBiomeTest::ReplaceSlotObject(*Style, ELevelSlotKind::Button, ALevelTileTestButton::StaticClass());
	}
	int32 Buttons = 0, Others = 0;
	for (int32 Seed = 1; Seed <= 8; ++Seed)
	{
		ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, nullptr, Biome, Seed);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
		{
			const EArenaTriggerKind Kind = ArenaPuzzles::GetTriggerKind(Puzzle.Spec.Kind);
			if (ArenaPuzzles::HasNoTriggers(Puzzle.Spec))
			{
				continue;
			}
			const int32 Expected = Kind == EArenaTriggerKind::Button ? 7 : Kind == EArenaTriggerKind::Mechanism ? 3 : 1;
			TestEqual(TEXT("A puzzle's effort is its hardest trigger prefab's"), Puzzle.Spec.TriggerEffort, Expected);
			TestTrue(TEXT("Its reward is at least that rare"), !Layout.Rewards.IsValidIndex(Puzzle.Reward) || Layout.Rewards[Puzzle.Reward].Quality >= Expected);
			(Kind == EArenaTriggerKind::Button ? Buttons : Others) += 1;
		}
		Builder->Destroy();
	}
	TestTrue(TEXT("Button puzzles and others seen"), Buttons > 0 && Others > 0);
	return true;
}

#endif
