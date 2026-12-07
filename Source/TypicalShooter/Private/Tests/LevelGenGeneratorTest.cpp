// Tests for the whole level generator: all steps together, retries on the next seeds (LevelGeneration R5, R9).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGenTestFixture.h"
#include "LevelGen/LevelGenerator.h"

namespace LevelGenGeneratorTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** No universal tile: straight / bent corridors, dead end and two of the four three-way shapes. Fails now and then. */
	TArray<const ULevelTileTemplate*> MakeSpottySet()
	{
		using namespace LevelGenTest;
		return {
			MakeCorridor(),
			MakeDeadEnd(),
			MakeTemplate(TEXT("Bent60"), {EHexFace::Right, EHexFace::BottomRight}),
			MakeTemplate(TEXT("Bent120"), {EHexFace::Right, EHexFace::BottomLeft}),
			MakeTemplate(TEXT("ForkY"), {EHexFace::Right, EHexFace::BottomLeft, EHexFace::TopLeft}),
			MakeTemplate(TEXT("ForkArrow"), {EHexFace::Right, EHexFace::BottomRight, EHexFace::BottomLeft}),
		};
	}

	FLevelShapeParams MakeSmallFlatParams()
	{
		FLevelShapeParams Params;
		Params.Radius = 2;
		Params.ExitCount = 2;
		Params.MinExitDistance = 3;
		Params.BranchChance = 0.3f;
		Params.LoopRatio = 0.f;
		Params.MaxHeight = 0;
		return Params;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenGenerateTest, "TypicalShooter.LevelGen.Layout.GenerateAllSteps", LevelGenGeneratorTest::Flags)
bool FLevelGenGenerateTest::RunTest(const FString& Parameters)
{
	const FLevelShapeParams Params = LevelGenTest::MakeShapeParams();
	const TArray<const ULevelTileTemplate*> Templates = LevelGenTest::MakeTemplateSet();
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		FLevelLayout Layout;
		int32 Attempts = 0;
		if (!TestTrue(FString::Printf(TEXT("Seed %d: generated"), Seed), LevelLayout::Generate(Params, Templates, Seed, 4, Layout, &Attempts)))
		{
			continue;
		}
		TestEqual(FString::Printf(TEXT("Seed %d: a universal tile never needs a retry"), Seed), Attempts, 1);
		TestEqual(FString::Printf(TEXT("Seed %d: layout keeps its seed"), Seed), Layout.Seed, Seed);
		TestEqual(FString::Printf(TEXT("Seed %d: every tile placed"), Seed), Layout.Placements.Num(), Layout.Graph.GetTiles().Num());
		TestTrue(FString::Printf(TEXT("Seed %d: edges built"), Seed), Layout.Edges.Num() > 0);
		TestTrue(FString::Printf(TEXT("Seed %d: markers placed"), Seed), Layout.MainPath.Num() > 0 && Layout.SpawnTiles.Num() > 0 && Layout.ContainerTiles.Num() > 0);
		TestTrue(FString::Printf(TEXT("Seed %d: gates open"), Seed), Layout.Graph.HasPassage(Layout.Points.Entrance, Layout.Points.EntranceFace));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenGenerateRetriesTest, "TypicalShooter.LevelGen.Layout.GenerateRetries", LevelGenGeneratorTest::Flags)
bool FLevelGenGenerateRetriesTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenGeneratorTest;
	const FLevelShapeParams Params = MakeSmallFlatParams();
	const TArray<const ULevelTileTemplate*> Templates = MakeSpottySet();
	AddExpectedError(TEXT("Level generation failed"), EAutomationExpectedErrorFlags::Contains, 0); // every give-up logs it

	int32 RetriedSeed = INDEX_NONE;
	for (int32 Seed = 1; Seed <= 300 && RetriedSeed == INDEX_NONE; ++Seed)
	{
		FLevelLayout Once, Retried;
		if (!LevelLayout::Generate(Params, Templates, Seed, 1, Once) && LevelLayout::Generate(Params, Templates, Seed, 10, Retried))
		{
			RetriedSeed = Seed;
			TestTrue(TEXT("The retry used a later seed"), Retried.Seed > Seed && Retried.Seed < Seed + 10);
			FLevelLayout Direct;
			TestTrue(TEXT("The seed that worked works directly"), LevelLayout::Generate(Params, Templates, Retried.Seed, 1, Direct));
			TestTrue(TEXT("Same seed, same layout"), Direct.Points.Entrance == Retried.Points.Entrance && Direct.Points.Exits == Retried.Points.Exits
				&& Direct.Placements.Num() == Retried.Placements.Num());
		}
	}
	TestNotEqual(TEXT("Some seed failed once and worked on a retry"), RetriedSeed, static_cast<int32>(INDEX_NONE));

	FLevelLayout Layout;
	int32 Attempts = 0;
	TestFalse(TEXT("Corridors alone never work"), LevelLayout::Generate(Params, {LevelGenTest::MakeCorridor()}, 5, 3, Layout, &Attempts));
	TestEqual(TEXT("Gave up after MaxAttempts"), Attempts, 3);
	return true;
}

#endif
