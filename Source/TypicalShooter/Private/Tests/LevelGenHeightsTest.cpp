// Tests for the height step of the level generator (LevelGeneration R8).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelGraph.h"
#include "LevelGen/LevelLayoutGraph.h"
#include "LevelGen/LevelLayoutHeights.h"
#include "LevelGen/LevelLayoutPoints.h"
#include "LevelGen/LevelShapeParams.h"

namespace LevelGenHeightsTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const FHhAxialCoord Start(6, 0);

	struct FResult
	{
		FLevelGraph Graph;
		FLevelHeights Heights;
	};

	FResult Generate(const int32 Seed, const FLevelShapeParams& Params)
	{
		FRandomStream Random(Seed);
		FResult Result;
		Result.Graph = LevelLayout::BuildGraph(LevelLayout::MakeRegion(Params.Radius), Start, Params, Random);
		Result.Heights = LevelLayout::AssignHeights(Result.Graph, Start, Params, Random);
		return Result;
	}

	FLevelShapeParams MakeParams(const float LoopRatio = 0.3f)
	{
		FLevelShapeParams Params;
		Params.Radius = 6;
		Params.LoopRatio = LoopRatio; // many loops: some join tiles two steps apart
		Params.MaxHeight = 3;
		Params.HeightChangeChance = 0.5f;
		return Params;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenHeightsWalkableTest, "TypicalShooter.LevelGen.Layout.HeightsWalkable", LevelGenHeightsTest::Flags)
bool FLevelGenHeightsWalkableTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenHeightsTest;
	const FLevelShapeParams Params = MakeParams();
	for (int32 Seed = 1; Seed <= 30; ++Seed)
	{
		const FResult Result = Generate(Seed, Params);
		TestEqual(FString::Printf(TEXT("Seed %d: every tile has a height"), Seed), Result.Heights.Num(), Result.Graph.GetTiles().Num());
		TSet<int32> Levels;
		for (const FHhAxialCoord& Tile : Result.Graph.GetTiles())
		{
			const int32 Height = Result.Heights.FindRef(Tile);
			Levels.Add(Height);
			TestTrue(FString::Printf(TEXT("Seed %d: height %d within 0..MaxHeight"), Seed, Height), Height >= 0 && Height <= Params.MaxHeight);
			for (const FHhAxialCoord& Linked : Result.Graph.GetLinkedTiles(Tile))
			{
				TestTrue(FString::Printf(TEXT("Seed %d: passage at most one step"), Seed), FMath::Abs(Result.Heights.FindRef(Linked) - Height) <= 1);
			}
		}
		TestTrue(FString::Printf(TEXT("Seed %d: heights vary"), Seed), Levels.Num() > 1);
		TestEqual(FString::Printf(TEXT("Seed %d: still all reachable"), Seed), LevelLayout::FindReachable(Result.Graph, Start).Num(), Result.Graph.GetTiles().Num());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenFlatLevelTest, "TypicalShooter.LevelGen.Layout.FlatLevel", LevelGenHeightsTest::Flags)
bool FLevelGenFlatLevelTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenHeightsTest;
	FLevelShapeParams Params = MakeParams();
	Params.MaxHeight = 0;

	FRandomStream Random(5);
	FLevelGraph Graph = LevelLayout::BuildGraph(LevelLayout::MakeRegion(Params.Radius), Start, Params, Random);
	TArray<int32> MasksBefore;
	for (const FHhAxialCoord& Tile : Graph.GetTiles())
	{
		MasksBefore.Add(Graph.GetPassageMask(Tile));
	}
	const FLevelHeights Heights = LevelLayout::AssignHeights(Graph, Start, Params, Random);

	TArray<int32> MasksAfter;
	for (const FHhAxialCoord& Tile : Graph.GetTiles())
	{
		MasksAfter.Add(Graph.GetPassageMask(Tile));
		TestEqual(TEXT("Flat level: every tile at 0"), Heights.FindRef(Tile, -1), 0);
	}
	TestEqual(TEXT("Flat level: no passage closed"), MasksAfter, MasksBefore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenHeightsDeterministicTest, "TypicalShooter.LevelGen.Layout.HeightsDeterministic", LevelGenHeightsTest::Flags)
bool FLevelGenHeightsDeterministicTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenHeightsTest;
	const FResult A = Generate(11, MakeParams());
	const FResult B = Generate(11, MakeParams());
	bool bSame = true;
	for (const FHhAxialCoord& Tile : A.Graph.GetTiles())
	{
		bSame &= A.Heights.FindRef(Tile) == B.Heights.FindRef(Tile) && A.Graph.GetPassageMask(Tile) == B.Graph.GetPassageMask(Tile);
	}
	TestTrue(TEXT("Same seed, same heights and passages"), bSame);
	return true;
}

#endif
