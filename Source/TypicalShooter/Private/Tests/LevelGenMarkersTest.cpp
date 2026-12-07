// Tests for the marker step of the level generator: main path, spawn and container tiles (LevelGeneration R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGenTestFixture.h"
#include "LevelGen/LevelLayoutMarkers.h"

namespace LevelGenMarkersTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	bool Generate(const int32 Seed, const FLevelShapeParams& Params, FLevelLayout& Layout)
	{
		if (!LevelGenTest::GenerateSteps(Seed, Params, LevelGenTest::MakeTemplateSet(), Layout))
		{
			return false;
		}
		FRandomStream Random(Seed + 1000);
		LevelLayout::PlaceMarkers(Layout, Params, Random);
		return true;
	}

	/** Tiles reachable from the entrance moving only over MainPath tiles. */
	TSet<FHhAxialCoord> ReachableOnPath(const FLevelLayout& Layout)
	{
		const TSet<FHhAxialCoord> Path(Layout.MainPath);
		TSet<FHhAxialCoord> Reached = {Layout.Points.Entrance};
		TArray<FHhAxialCoord> Queue = {Layout.Points.Entrance};
		for (int32 Head = 0; Head < Queue.Num(); ++Head)
		{
			for (const FHhAxialCoord& Linked : Layout.Graph.GetLinkedTiles(Queue[Head]))
			{
				if (Path.Contains(Linked) && !Reached.Contains(Linked))
				{
					Reached.Add(Linked);
					Queue.Add(Linked);
				}
			}
		}
		return Reached;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenPathDistancesTest, "TypicalShooter.LevelGen.Graph.Distances", LevelGenMarkersTest::Flags)
bool FLevelGenPathDistancesTest::RunTest(const FString& Parameters)
{
	FLevelGraph Graph;
	const FHhAxialCoord A(0, 0), B(1, 0), C(2, 0), Lone(0, 2);
	for (const FHhAxialCoord& Tile : {A, B, C, Lone})
	{
		Graph.AddTile(Tile);
	}
	Graph.Connect(A, B);
	Graph.Connect(B, C);
	const TMap<FHhAxialCoord, int32> Distances = LevelLayout::FindDistances(Graph, A);
	TestEqual(TEXT("Start is 0 steps away"), Distances.FindRef(A, -1), 0);
	TestEqual(TEXT("C is 2 steps away"), Distances.FindRef(C, -1), 2);
	TestFalse(TEXT("Unreachable tile has no distance"), Distances.Contains(Lone));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenMarkersTest, "TypicalShooter.LevelGen.Layout.Markers", LevelGenMarkersTest::Flags)
bool FLevelGenMarkersTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenMarkersTest;
	const FLevelShapeParams Params = LevelGenTest::MakeShapeParams();
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelLayout Layout;
		if (!TestTrue(FString::Printf(TEXT("Seed %d: generated"), Seed), Generate(Seed, Params, Layout)))
		{
			continue;
		}
		const TSet<FHhAxialCoord> Path(Layout.MainPath);
		const TSet<FHhAxialCoord> OnPath = ReachableOnPath(Layout);
		TestEqual(FString::Printf(TEXT("Seed %d: main path tiles unique"), Seed), Path.Num(), Layout.MainPath.Num());
		TestEqual(FString::Printf(TEXT("Seed %d: main path is connected"), Seed), OnPath.Num(), Path.Num());
		for (const FHhAxialCoord& Exit : Layout.Points.Exits)
		{
			TestTrue(FString::Printf(TEXT("Seed %d: the main path leads to every exit"), Seed), OnPath.Contains(Exit));
		}

		const TMap<FHhAxialCoord, int32> Distances = LevelLayout::FindDistances(Layout.Graph, Layout.Points.Entrance);
		TestEqual(FString::Printf(TEXT("Seed %d: spawn count"), Seed), Layout.SpawnTiles.Num(), Params.SpawnCount);
		TestEqual(FString::Printf(TEXT("Seed %d: spawn tiles unique"), Seed), TSet<FHhAxialCoord>(Layout.SpawnTiles).Num(), Layout.SpawnTiles.Num());
		for (const FHhAxialCoord& Spawn : Layout.SpawnTiles)
		{
			TestTrue(FString::Printf(TEXT("Seed %d: spawn far from the entrance"), Seed), Distances.FindRef(Spawn) >= Params.MinSpawnDistance);
			TestFalse(FString::Printf(TEXT("Seed %d: spawn is not an exit"), Seed), Layout.Points.Exits.Contains(Spawn));
			TestFalse(FString::Printf(TEXT("Seed %d: spawn is not a container tile"), Seed), Layout.ContainerTiles.Contains(Spawn));
		}

		TestEqual(FString::Printf(TEXT("Seed %d: container count"), Seed), Layout.ContainerTiles.Num(), Params.ContainerCount);
		int32 OffPathDeadEnds = 0;
		for (const FHhAxialCoord& Tile : Layout.Graph.GetTiles())
		{
			OffPathDeadEnds += !Path.Contains(Tile) && Layout.Graph.GetLinkedTiles(Tile).Num() == 1 ? 1 : 0;
		}
		for (const FHhAxialCoord& Container : Layout.ContainerTiles)
		{
			TestFalse(FString::Printf(TEXT("Seed %d: container off the main path"), Seed), Path.Contains(Container));
			if (OffPathDeadEnds >= Params.ContainerCount)
			{
				TestEqual(FString::Printf(TEXT("Seed %d: containers in dead ends first"), Seed), Layout.Graph.GetLinkedTiles(Container).Num(), 1);
			}
		}
	}
	return true;
}

#endif
