// A puzzle hosted outside an arena (a reward room off a corridor) has no follow-up fight: corridors have no encounter and no
// spawn points (BiomeSettings R6a, LevelGenerationRules B6).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsSidePuzzleFollowUpTest, "TypicalShooter.LevelRooms.SidePuzzleNoFollowUp", LevelRoomsTest::Flags)
bool FLevelRoomsSidePuzzleFollowUpTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.SideRewardRoomShare = 1.f;
	Params.RewardRoomCount = {3, 3};
	for (FArenaPuzzleChances* Chances : {&Params.Puzzles.RewardRoom, &Params.Puzzles.UpgradedReward})
	{
		Chances->WaveChance = 0.5f;
		Chances->BossChance = 0.5f;
	}
	int32 Side = 0;
	int32 InArenas = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
		{
			continue;
		}
		for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
		{
			if (Layout.Blocks[Puzzle.Block].IsArena())
			{
				InArenas += Puzzle.Spec.FollowUp != EArenaPuzzleFollowUp::None ? 1 : 0;
				continue;
			}
			++Side;
			TestEqual(FString::Printf(TEXT("Seed %d: a puzzle off an arena has no follow-up"), Seed), Puzzle.Spec.FollowUp, EArenaPuzzleFollowUp::None);
		}
	}
	TestTrue(TEXT("Puzzles off the arenas appear"), Side > 0);
	TestTrue(TEXT("Arena puzzles still get follow-ups"), InArenas > 0);
	return true;
}

#endif
