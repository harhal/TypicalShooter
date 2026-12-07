// Tests for gates and edge classification of the level generator (LevelGeneration R6, R10).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HhGridFunctions.h"
#include "LevelGenTestFixture.h"
#include "LevelGen/LevelLayout.h"
#include "LevelGen/LevelLayoutEdges.h"
#include "LevelGen/LevelLayoutGraph.h"
#include "LevelGen/LevelShapeParams.h"

namespace LevelGenEdgesTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const FHhAxialCoord Origin(0, 0);

	FLevelShapeParams MakeParams()
	{
		FLevelShapeParams Params;
		Params.Radius = 5;
		Params.ExitCount = 3;
		Params.MinExitDistance = 4;
		Params.MaxHeight = 2;
		Params.HeightChangeChance = 0.4f;
		return Params;
	}

	/** Steps 1-5 of the generator with the test template set; false if a step failed. */
	bool Generate(const int32 Seed, const FLevelShapeParams& Params, const TArray<const ULevelTileTemplate*>& Templates, FLevelLayout& Layout)
	{
		FRandomStream Random(Seed);
		if (!LevelLayout::PickPoints(Params, Random, Layout.Points))
		{
			return false;
		}
		Layout.Graph = LevelLayout::BuildGraph(LevelLayout::MakeRegion(Params.Radius), Layout.Points.Entrance, Params, Random);
		LevelLayout::OpenGates(Layout.Graph, Layout.Points);
		Layout.Heights = LevelLayout::AssignHeights(Layout.Graph, Layout.Points.Entrance, Params, Random);
		FHhAxialCoord Failed;
		if (!LevelLayout::MatchTemplates(Layout.Graph, Layout.Heights, Templates, Random, Layout.Placements, Failed))
		{
			return false;
		}
		LevelLayout::BuildEdges(Layout);
		return true;
	}

	bool IsOutside(const FHhAxialCoord& Tile, const EHexFace Face, const int32 Radius)
	{
		return UHhGridFunctions::GetHexDistance(HexFaces::GetNeighbor(Tile, Face), Origin) > Radius;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenGraphOpenToOutsideTest, "TypicalShooter.LevelGen.Graph.OpenToOutside", LevelGenEdgesTest::Flags)
bool FLevelGenGraphOpenToOutsideTest::RunTest(const FString& Parameters)
{
	FLevelGraph Graph;
	const FHhAxialCoord A(0, 0), B(1, 0);
	Graph.AddTile(A);
	Graph.AddTile(B);
	TestFalse(TEXT("A face with a graph tile behind it is not a gate"), Graph.OpenToOutside(A, EHexFace::Right));
	TestTrue(TEXT("A face looking out of the graph opens"), Graph.OpenToOutside(A, EHexFace::Left));
	TestTrue(TEXT("The gate is an open face"), Graph.HasPassage(A, EHexFace::Left));
	TestEqual(TEXT("A gate counts in the degree"), Graph.GetDegree(A), 1);
	TestEqual(TEXT("Linked tiles skip the gate"), Graph.GetLinkedTiles(A).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenGateFacesTest, "TypicalShooter.LevelGen.Layout.GateFaces", LevelGenEdgesTest::Flags)
bool FLevelGenGateFacesTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenEdgesTest;
	const FLevelShapeParams Params = MakeParams();
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FRandomStream Random(Seed);
		FLevelPoints Points;
		if (!TestTrue(FString::Printf(TEXT("Seed %d: points"), Seed), LevelLayout::PickPoints(Params, Random, Points)))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("Seed %d: entrance gate looks outside"), Seed), IsOutside(Points.Entrance, Points.EntranceFace, Params.Radius));
		if (TestEqual(FString::Printf(TEXT("Seed %d: a gate face per exit"), Seed), Points.ExitFaces.Num(), Points.Exits.Num()))
		{
			for (int32 Index = 0; Index < Points.Exits.Num(); ++Index)
			{
				TestTrue(FString::Printf(TEXT("Seed %d: exit %d gate looks outside"), Seed, Index), IsOutside(Points.Exits[Index], Points.ExitFaces[Index], Params.Radius));
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenEdgesSymmetricTest, "TypicalShooter.LevelGen.Layout.EdgesSymmetric", LevelGenEdgesTest::Flags)
bool FLevelGenEdgesSymmetricTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenEdgesTest;
	const FLevelShapeParams Params = MakeParams();
	const TArray<const ULevelTileTemplate*> Templates = {LevelGenTest::MakeFlat(), LevelGenTest::MakeCorridor(), LevelGenTest::MakeDeadEnd(), LevelGenTest::MakeRamp()};
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelLayout Layout;
		if (!TestTrue(FString::Printf(TEXT("Seed %d: generated (gate faces get passable templates)"), Seed), Generate(Seed, Params, Templates, Layout)))
		{
			continue;
		}
		int32 InnerFaces = 0, OuterFaces = 0;
		for (const FHhAxialCoord& Tile : Layout.Graph.GetTiles())
		{
			for (int32 Index = 0; Index < HexFaces::Num; ++Index)
			{
				const EHexFace Face = HexFaces::FromIndex(Index);
				const FLevelEdge Edge = LevelLayout::ClassifyEdge(Layout, Tile, Face);
				const FHhAxialCoord Neighbor = HexFaces::GetNeighbor(Tile, Face);
				if (!Layout.Graph.Contains(Neighbor))
				{
					++OuterFaces;
					TestTrue(FString::Printf(TEXT("Seed %d: outer face is a border or a gate"), Seed), Edge.Kind == ELevelEdgeKind::Border
						|| Edge.Kind == ELevelEdgeKind::EntranceGate || Edge.Kind == ELevelEdgeKind::ExitGate);
					continue;
				}
				++InnerFaces;
				const FLevelEdge Back = LevelLayout::ClassifyEdge(Layout, Neighbor, HexFaces::Opposite(Face));
				TestEqual(FString::Printf(TEXT("Seed %d: same kind from both sides"), Seed), Back.Kind, Edge.Kind);
				TestTrue(FString::Printf(TEXT("Seed %d: floors swap"), Seed), Back.FloorHere == Edge.FloorThere && Back.FloorThere == Edge.FloorHere);
				const int32 Step = FMath::Abs(Edge.FloorHere - Edge.FloorThere);
				TestEqual(FString::Printf(TEXT("Seed %d: passage only between open faces"), Seed), Edge.Kind != ELevelEdgeKind::Wall, Layout.Graph.HasPassage(Tile, Face));
				TestTrue(FString::Printf(TEXT("Seed %d: passage floors level, ledge one step"), Seed),
					(Edge.Kind == ELevelEdgeKind::Passage && Step == 0) || (Edge.Kind == ELevelEdgeKind::Ledge && Step == 1) || Edge.Kind == ELevelEdgeKind::Wall);
			}
		}
		TestEqual(FString::Printf(TEXT("Seed %d: each face listed once"), Seed), Layout.Edges.Num(), InnerFaces / 2 + OuterFaces);
		TestEqual(FString::Printf(TEXT("Seed %d: one entrance gate"), Seed),
			Layout.Edges.FilterByPredicate([](const FLevelEdge& Edge) { return Edge.Kind == ELevelEdgeKind::EntranceGate; }).Num(), 1);
		TestEqual(FString::Printf(TEXT("Seed %d: an exit gate per exit"), Seed),
			Layout.Edges.FilterByPredicate([](const FLevelEdge& Edge) { return Edge.Kind == ELevelEdgeKind::ExitGate; }).Num(), Params.ExitCount);
	}
	return true;
}

#endif
