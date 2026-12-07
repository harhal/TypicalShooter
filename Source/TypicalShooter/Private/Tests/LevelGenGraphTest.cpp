// Tests for the level passage graph and the maze step (LevelGeneration R5, R7).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelGraph.h"
#include "LevelGen/LevelLayoutGraph.h"
#include "LevelGen/LevelLayoutPoints.h"
#include "LevelGen/LevelShapeParams.h"

namespace LevelGenGraphTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const FHhAxialCoord Start(6, 0);

	FLevelGraph Build(const int32 Seed, const float LoopRatio = 0.1f)
	{
		FLevelShapeParams Params;
		Params.Radius = 6;
		Params.LoopRatio = LoopRatio;
		FRandomStream Random(Seed);
		return LevelLayout::BuildGraph(LevelLayout::MakeRegion(Params.Radius), Start, Params, Random);
	}

	int32 CountPassages(const FLevelGraph& Graph)
	{
		int32 Ends = 0;
		for (const FHhAxialCoord& Tile : Graph.GetTiles())
		{
			Ends += Graph.GetDegree(Tile);
		}
		return Ends / 2;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenGraphConnectTest, "TypicalShooter.LevelGen.Graph.ConnectBothSides", LevelGenGraphTest::Flags)
bool FLevelGenGraphConnectTest::RunTest(const FString& Parameters)
{
	FLevelGraph Graph;
	const FHhAxialCoord A(0, 0), B(1, 0), Far(3, 0);
	Graph.AddTile(A);
	Graph.AddTile(B);
	Graph.AddTile(Far);
	TestTrue(TEXT("Adjacent tiles connect"), Graph.Connect(A, B));
	TestTrue(TEXT("A opens towards B (Right)"), Graph.HasPassage(A, EHexFace::Right));
	TestTrue(TEXT("B opens towards A (Left)"), Graph.HasPassage(B, EHexFace::Left));
	TestEqual(TEXT("B links back to A"), Graph.GetLinkedTiles(B), TArray<FHhAxialCoord>{A});
	TestFalse(TEXT("Non-adjacent tiles do not connect"), Graph.Connect(A, Far));
	TestFalse(TEXT("Tiles outside the graph do not connect"), Graph.Connect(A, FHhAxialCoord(0, 1)));
	TestEqual(TEXT("Far tile stays a closed room"), Graph.GetDegree(Far), 0);
	Graph.Disconnect(B, A);
	TestFalse(TEXT("Disconnect closes A's side"), Graph.HasPassage(A, EHexFace::Right));
	TestFalse(TEXT("Disconnect closes B's side"), Graph.HasPassage(B, EHexFace::Left));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenConnectedTest, "TypicalShooter.LevelGen.Layout.Connected", LevelGenGraphTest::Flags)
bool FLevelGenConnectedTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenGraphTest;
	const TArray<FHhAxialCoord> Region = LevelLayout::MakeRegion(6);
	for (int32 Seed = 1; Seed <= 30; ++Seed)
	{
		const FLevelGraph Graph = Build(Seed);
		TestEqual(FString::Printf(TEXT("Seed %d: every region tile is in the graph"), Seed), Graph.GetTiles().Num(), Region.Num());
		TestEqual(FString::Printf(TEXT("Seed %d: every tile reachable from the start"), Seed), LevelLayout::FindReachable(Graph, Start).Num(), Region.Num());
		for (const FHhAxialCoord& Tile : Graph.GetTiles())
		{
			for (const FHhAxialCoord& Linked : Graph.GetLinkedTiles(Tile))
			{
				TestTrue(FString::Printf(TEXT("Seed %d: passages stay inside the region"), Seed), Graph.Contains(Linked));
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenDeadEndsTest, "TypicalShooter.LevelGen.Layout.DeadEnds", LevelGenGraphTest::Flags)
bool FLevelGenDeadEndsTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenGraphTest;
	for (int32 Seed = 1; Seed <= 30; ++Seed)
	{
		const FLevelGraph Tree = Build(Seed, 0.f);
		TestEqual(FString::Printf(TEXT("Seed %d: without loops the maze is a tree"), Seed), CountPassages(Tree), Tree.GetTiles().Num() - 1);

		const FLevelGraph Graph = Build(Seed);
		TestTrue(FString::Printf(TEXT("Seed %d: loops add passages"), Seed), CountPassages(Graph) > CountPassages(Tree));
		const int32 DeadEnds = Graph.GetTiles().FilterByPredicate([&Graph](const FHhAxialCoord& Tile) { return Graph.GetDegree(Tile) == 1; }).Num();
		TestTrue(FString::Printf(TEXT("Seed %d: at least 10%% dead ends (%d of %d)"), Seed, DeadEnds, Graph.GetTiles().Num()),
			DeadEnds * 10 >= Graph.GetTiles().Num());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenGraphDeterministicTest, "TypicalShooter.LevelGen.Layout.Deterministic", LevelGenGraphTest::Flags)
bool FLevelGenGraphDeterministicTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenGraphTest;
	auto Masks = [](const FLevelGraph& Graph)
	{
		TArray<int32> Result;
		for (const FHhAxialCoord& Tile : Graph.GetTiles())
		{
			Result.Add(Graph.GetPassageMask(Tile));
		}
		return Result;
	};
	TestEqual(TEXT("Same seed, same maze"), Masks(Build(42)), Masks(Build(42)));
	TestNotEqual(TEXT("Different seed, different maze"), Masks(Build(42)), Masks(Build(43)));
	return true;
}

#endif
