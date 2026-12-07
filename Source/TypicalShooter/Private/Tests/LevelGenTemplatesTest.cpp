// Tests for template matching and the template set validator (LevelGeneration R9).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGenTestFixture.h"
#include "LevelGen/LevelGraph.h"
#include "LevelGen/LevelLayoutGraph.h"
#include "LevelGen/LevelLayoutHeights.h"
#include "LevelGen/LevelLayoutPoints.h"
#include "LevelGen/LevelLayoutTemplates.h"
#include "LevelGen/LevelShapeParams.h"
#include "LevelGen/LevelTemplateSetValidator.h"

namespace LevelGenTemplatesTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const FHhAxialCoord Start(6, 0);

	struct FLevel
	{
		FLevelGraph Graph;
		FLevelHeights Heights;
		FLevelPlacements Placements;
		FHhAxialCoord FailedTile;
		bool bMatched = false;
	};

	FLevel Generate(const int32 Seed, const TArray<const ULevelTileTemplate*>& Templates)
	{
		FLevelShapeParams Params;
		Params.Radius = 6;
		Params.MaxHeight = 2;
		Params.HeightChangeChance = 0.4f;
		FRandomStream Random(Seed);
		FLevel Level;
		Level.Graph = LevelLayout::BuildGraph(LevelLayout::MakeRegion(Params.Radius), Start, Params, Random);
		Level.Heights = LevelLayout::AssignHeights(Level.Graph, Start, Params, Random);
		Level.bMatched = LevelLayout::MatchTemplates(Level.Graph, Level.Heights, Templates, Random, Level.Placements, Level.FailedTile);
		return Level;
	}

	/** Flat, Corridor, DeadEnd, Ramp - in this order. */
	TArray<const ULevelTileTemplate*> FullSet()
	{
		using namespace LevelGenTest;
		return {MakeFlat(), MakeCorridor(), MakeDeadEnd(), MakeRamp()};
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenTemplatesMatchTest, "TypicalShooter.LevelGen.Layout.TemplatesMatch", LevelGenTemplatesTest::Flags)
bool FLevelGenTemplatesMatchTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenTemplatesTest;
	const TArray<const ULevelTileTemplate*> Templates = FullSet();
	TSet<const ULevelTileTemplate*> Used;
	for (int32 Seed = 1; Seed <= 30; ++Seed)
	{
		const FLevel Level = Generate(Seed, Templates);
		if (!TestTrue(FString::Printf(TEXT("Seed %d: every tile matched"), Seed), Level.bMatched))
		{
			continue;
		}
		for (const FHhAxialCoord& Tile : Level.Graph.GetTiles())
		{
			const FLevelTilePlacement* Placement = Level.Placements.Find(Tile);
			if (!TestNotNull(FString::Printf(TEXT("Seed %d: tile placed"), Seed), Placement) || !Placement->Template)
			{
				continue;
			}
			Used.Add(Placement->Template);
			TestTrue(FString::Printf(TEXT("Seed %d: rotation allowed"), Seed), Placement->Template->IsRotationAllowed(Placement->Rotation));
			const int32 Passages = Level.Graph.GetPassageMask(Tile);
			TestEqual(FString::Printf(TEXT("Seed %d: passages are possible passages of %s"), Seed, *Placement->Template->GetName()),
				Passages & Placement->Template->GetPassageMask(Placement->Rotation), Passages);
			for (int32 Index = 0; Index < HexFaces::Num; ++Index)
			{
				const EHexFace Face = HexFaces::FromIndex(Index);
				if (!Level.Graph.HasPassage(Tile, Face))
				{
					continue;
				}
				const FHhAxialCoord Neighbor = HexFaces::GetNeighbor(Tile, Face);
				const int32 Here = LevelLayout::GetFloorHeight(*Placement, Level.Heights.FindRef(Tile), Face);
				const int32 There = LevelLayout::GetFloorHeight(Level.Placements.FindRef(Neighbor), Level.Heights.FindRef(Neighbor), HexFaces::Opposite(Face));
				TestTrue(FString::Printf(TEXT("Seed %d: passage floors within one step (%d vs %d)"), Seed, Here, There), FMath::Abs(Here - There) <= 1);
			}
		}
	}
	TestTrue(TEXT("Ramps are used where the height changes"), Used.Contains(Templates[3]));
	TestTrue(TEXT("Dead-end templates are used for dead ends"), Used.Contains(Templates[2]));
	TestTrue(TEXT("Corridors are used"), Used.Contains(Templates[1]));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenTemplatesMissingTest, "TypicalShooter.LevelGen.Layout.TemplatesMissing", LevelGenTemplatesTest::Flags)
bool FLevelGenTemplatesMissingTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenTemplatesTest;
	const FLevel Level = Generate(3, {LevelGenTest::MakeCorridor()});
	TestFalse(TEXT("Corridors alone cannot build a branching maze"), Level.bMatched);
	TestTrue(TEXT("The failed tile is reported"), Level.Graph.Contains(Level.FailedTile) && !Level.Placements.Contains(Level.FailedTile));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenTemplatesDeterministicTest, "TypicalShooter.LevelGen.Layout.TemplatesDeterministic", LevelGenTemplatesTest::Flags)
bool FLevelGenTemplatesDeterministicTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenTemplatesTest;
	const TArray<const ULevelTileTemplate*> Templates = FullSet();
	const FLevel A = Generate(21, Templates);
	const FLevel B = Generate(21, Templates);
	bool bSame = A.Placements.Num() == B.Placements.Num();
	for (const TPair<FHhAxialCoord, FLevelTilePlacement>& Pair : A.Placements)
	{
		const FLevelTilePlacement Other = B.Placements.FindRef(Pair.Key);
		bSame &= Other.Template == Pair.Value.Template && Other.Rotation == Pair.Value.Rotation;
	}
	TestTrue(TEXT("Same seed, same templates and rotations"), bSame);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenValidatorReportsGapsTest, "TypicalShooter.LevelGen.Data.ValidatorReportsGaps", LevelGenTemplatesTest::Flags)
bool FLevelGenValidatorReportsGapsTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenTest;
	const TArray<const ULevelTileTemplate*> Partial = {MakeCorridor(), MakeDeadEnd()};
	const int32 Straight = HexFaces::Bit(EHexFace::BottomRight) | HexFaces::Bit(EHexFace::TopLeft);
	const int32 Fork = HexFaces::Bit(EHexFace::Right) | HexFaces::Bit(EHexFace::BottomLeft) | HexFaces::Bit(EHexFace::TopLeft);
	TestTrue(TEXT("A rotated corridor covers a straight passage"), LevelTemplateSetValidator::CoversPassageMask(Partial, Straight));
	TestFalse(TEXT("Nothing covers a fork"), LevelTemplateSetValidator::CoversPassageMask(Partial, Fork));
	TestFalse(TEXT("No universal template in the partial set"), LevelTemplateSetValidator::HasUniversalTemplate(Partial));
	TestTrue(TEXT("Partial set reports problems"), LevelTemplateSetValidator::Validate(Partial).Num() > 0);

	ULevelTileTemplate* OneWayFlat = MakeFlat(TEXT("OneWayFlat"));
	OneWayFlat->AllowedRotations = 1;
	TestTrue(TEXT("A flat template open everywhere is universal in any one rotation"), LevelTemplateSetValidator::HasUniversalTemplate({OneWayFlat}));

	ULevelTileTemplate* Raised = MakeFlat(TEXT("Raised"));
	Raised->Faces[0].HeightOffset = 1;
	TestFalse(TEXT("A template with a raised face is not universal"), LevelTemplateSetValidator::HasUniversalTemplate({Raised}));

	TestEqual(TEXT("Full set has no problems"), LevelTemplateSetValidator::Validate({MakeFlat(), MakeCorridor()}).Num(), 0);
	return true;
}

#endif
