// The shape of a run level comes from its layout profile asset (BiomeSettings R12): counts, sizes, chances, puzzles, rarity
// steps. Bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunBuildTestFixture.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"
#include "LevelRoomsTestFixture.h"
#include "Run/RunLevels.h"

namespace RunLayoutProfileTest
{
	const ULevelLayoutProfile* MakeProfile(const int32 ArenaCount)
	{
		ULevelLayoutProfile* Profile = NewObject<ULevelLayoutProfile>();
		Profile->Rooms.ArenaCount = ArenaCount;
		return Profile;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunLayoutProfileLevelsTest, "TypicalShooter.Run.Layout.ProfilePerLevel", RunBuildTest::Flags)
bool FRunLayoutProfileLevelsTest::RunTest(const FString& Parameters)
{
	using namespace RunLayoutProfileTest;
	ShootingTest::FWorldFixture Fixture(true);
	RunBuildTest::FRun Run;
	Run.Definition->Levels[0].LayoutProfile = MakeProfile(1);
	Run.Definition->Levels[1].LayoutProfile = MakeProfile(3);
	ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, Run.Definition, nullptr, 7);
	if (!TestTrue(TEXT("Built"), Builder->GetExits().Num() > 0))
	{
		return false;
	}
	TestEqual(TEXT("The first level's big arenas by its profile"), Builder->GetLayout().BigArenas.Num(), 1);
	for (const ALevelExit* Exit : Builder->GetExits())
	{
		TestEqual(TEXT("An exit carries the next level's profile"), Exit->GetNextParams().Rooms.ArenaCount, 3);
	}
	RunBuildTest::UseFirstExit(Fixture, *Builder);
	TestEqual(TEXT("On the second level"), Builder->GetRunLevelNumber(), 2);
	TestEqual(TEXT("The second level's big arenas by its profile"), Builder->GetLayout().BigArenas.Num(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunLayoutProfileNoRunTest, "TypicalShooter.Run.Layout.ProfileWithoutRun", RunBuildTest::Flags)
bool FRunLayoutProfileNoRunTest::RunTest(const FString& Parameters)
{
	using namespace RunLayoutProfileTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelRoomsBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = RunBuildTest::MakeBiome();
	Builder->LayoutProfile = MakeProfile(1);
	Builder->Seed = 7;
	Builder->FinishSpawning(FTransform::Identity);
	TestEqual(TEXT("Without a run: the builder's own profile"), Builder->GetLayout().BigArenas.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunLayoutProfileCheckTest, "TypicalShooter.Run.Layout.ProfileCheck", RunBuildTest::Flags)
bool FRunLayoutProfileCheckTest::RunTest(const FString& Parameters)
{
	ULevelLayoutProfile* Profile = NewObject<ULevelLayoutProfile>();
	TestEqual(TEXT("The default shape generates"), LevelLayoutProfiles::Check(*Profile).Num(), 0);
	AddExpectedError(TEXT("Room level generation failed"), EAutomationExpectedErrorFlags::Contains, 0);
	Profile->Rooms.Radius = 2;
	Profile->Rooms.LayerCount = 1;
	Profile->Rooms.ArenaCount = 6;
	TestTrue(TEXT("Six big arenas in a tiny level never fit: a problem"), LevelLayoutProfiles::Check(*Profile).Num() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunLayoutTerraceTest, "TypicalShooter.Run.Layout.TerraceShare", RunBuildTest::Flags)
bool FRunLayoutTerraceTest::RunTest(const FString& Parameters)
{
	auto CountRaised = [](const FLevelTwoLayerParams& TwoLayer, float& OutShare)
	{
		FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
		LevelRoomsTest::SetHeights(Params, {ELevelRoomHeight::TwoLayer});
		Params.TwoLayer = TwoLayer;
		int32 Raised = 0;
		int32 Terrace = 0;
		int32 Floor = 0;
		for (int32 Seed = 1; Seed <= 20; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (!LevelRoomsTest::BuildPlan(Seed, Params, Layout))
			{
				continue;
			}
			for (const int32 Arena : Layout.BigArenas)
			{
				const FLevelBlock& Block = Layout.Blocks[Arena];
				if (Block.Ramps.IsEmpty())
				{
					continue;
				}
				++Raised;
				const int32 Low = Block.Cells.FilterByPredicate([&Block](const FLevelCell& Cell) { return Cell.Layer == Block.Ramps[0].Cell.Layer; }).Num();
				Floor += Low;
				Terrace += Block.Cells.Num() - Low;
			}
		}
		OutShare = Floor > 0 ? static_cast<float>(Terrace) / Floor : 0.f;
		return Raised;
	};
	float Half = 0.f;
	float Small = 0.f;
	float None = 0.f;
	TestTrue(TEXT("Default: raised arenas"), CountRaised(FLevelTwoLayerParams(), Half) > 0);
	TestTrue(TEXT("A smaller share: still raised"), CountRaised({0.25f, 4}, Small) > 0);
	TestTrue(FString::Printf(TEXT("... with a smaller terrace (%.2f < %.2f)"), Small, Half), Small < Half);
	TestEqual(TEXT("More floor cells asked than arenas have: none raised"), CountRaised({0.5f, 1000}, None), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunLayoutPuzzleStepsTest, "TypicalShooter.Run.Layout.PuzzleRaritySteps", RunBuildTest::Flags)
bool FRunLayoutPuzzleStepsTest::RunTest(const FString& Parameters)
{
	const FArenaPuzzleRewardSteps Steps{10, 20, 30, 1, 2};
	TestEqual(TEXT("Easy"), ArenaPuzzles::GetRewardStep(EArenaPuzzleKind::PressButton, EArenaPuzzleFollowUp::None, Steps), 10);
	TestEqual(TEXT("Medium and a wave"), ArenaPuzzles::GetRewardStep(EArenaPuzzleKind::DestroyAllObjects, EArenaPuzzleFollowUp::Wave, Steps), 21);
	TestEqual(TEXT("Hard and a boss"), ArenaPuzzles::GetRewardStep(EArenaPuzzleKind::PressAllButtonsTimed, EArenaPuzzleFollowUp::Boss, Steps), 32);

	// The steps of the level's params reach the rewards.
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.RaritySteps.Puzzle = {100, 100, 100, 0, 0};
	int32 Checked = 0;
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
		{
			continue;
		}
		for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
		{
			TestTrue(TEXT("A puzzle's reward rises by the params' step"), Layout.Rewards[Puzzle.Reward].Quality >= 100);
			++Checked;
		}
	}
	TestTrue(TEXT("Puzzles checked"), Checked > 0);
	return true;
}

#endif
