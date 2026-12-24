// A multi-tile structure (CoreEditor R5): a rigid template of cells with parts on them, turned as one; its checks.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelTileTestMake.h"
#include "Hex/HexFaces.h"
#include "LevelGen/Tiles/LevelCoreFootprint.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace StructureTilesTemplateTest
{
	int32 Count(const TArray<FLevelTileIssue>& Issues, const ELevelTileIssueSeverity Severity)
	{
		return Issues.FilterByPredicate([Severity](const FLevelTileIssue& Issue) { return Issue.Severity == Severity; }).Num();
	}

	FLevelStructurePart MakePart(const int32 Q, const int32 R, const int32 Facing)
	{
		FLevelStructurePart Part;
		Part.Prefab = AActor::StaticClass();
		Part.Offset = FHhAxialCoord(Q, R);
		Part.Facing = Facing;
		return Part;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStructureTilesTemplateTest, "TypicalShooter.StructureTiles.Template",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FStructureTilesTemplateTest::RunTest(const FString& Parameters)
{
	using namespace StructureTilesTemplateTest;
	using ERole = ELevelTileCellRole;
	using ESeverity = ELevelTileIssueSeverity;
	FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	Geometry.TileSize = 800.f;
	Geometry.LayerHeight = 600.f;

	// An emitter on the anchor facing right, a catcher two cells on facing back, a free cell between them.
	ALevelStructureTileActor* Structure = NewObject<ALevelStructureTileActor>();
	TestTrue(TEXT("A structure tile has the Structure role"), Structure->TileRole == ELevelTileRole::Structure);
	Structure->Cells = {{FHhAxialCoord(0, 0), ERole::Solid}, {FHhAxialCoord(1, 0), ERole::Free}, {FHhAxialCoord(2, 0), ERole::Solid}};
	Structure->Parts = {MakePart(0, 0, 0), MakePart(2, 0, 3)};

	const TArray<FLevelStructurePartPlacement> Placed = Structure->PlaceParts(FLevelCell(4, -2, 1), 0);
	if (TestEqual(TEXT("Both parts placed"), Placed.Num(), 2))
	{
		TestTrue(TEXT("Emitter on the anchor"), Placed[0].Cell == FLevelCell(4, -2, 1) && Placed[0].Face == EHexFace(0));
		TestTrue(TEXT("Catcher two cells on, facing back"), Placed[1].Cell == FLevelCell(6, -2, 1) && Placed[1].Face == EHexFace(3));
	}
	const TArray<FLevelStructurePartPlacement> Turned = Structure->PlaceParts(FLevelCell(4, -2, 1), 2);
	if (TestEqual(TEXT("Turned: both parts"), Turned.Num(), 2))
	{
		const FHhAxialCoord Offset = LevelCoreFootprint::Rotate(FHhAxialCoord(2, 0), 2);
		TestTrue(TEXT("The catcher's cell turns with the structure"), Turned[1].Cell == FLevelCell(4 + Offset.CellCoord.X, -2 + Offset.CellCoord.Y, 1));
		TestTrue(TEXT("Its facing turns along"), Turned[1].Face == HexFaces::FromIndex(5) && Turned[0].Face == HexFaces::FromIndex(2));
	}
	const FTransform Transform = ALevelStructureTileActor::GetPartTransform(Placed[1], Geometry);
	TestTrue(TEXT("A part stands on its cell's floor"), Transform.GetLocation().Equals(Geometry.GetCellLocation(FLevelCell(6, -2, 1)), 0.1));
	TestTrue(TEXT("... facing its face"), FMath::IsNearlyEqual(FRotator::NormalizeAxis(Transform.Rotator().Yaw), FRotator::NormalizeAxis(180.f), 0.1f));

	TestEqual(TEXT("A sound structure has no issues"), LevelTileValidation::Check(*Structure, nullptr, Geometry).Num(), 0);

	Structure->Parts.Add(MakePart(1, 0, 0));
	TestEqual(TEXT("A part on a Free cell is warned about"), Count(LevelTileValidation::Check(*Structure, nullptr, Geometry), ESeverity::Warning), 1);
	Structure->Parts.Last() = MakePart(0, 2, 0);
	TestEqual(TEXT("A part off the structure's cells is an error"), Count(LevelTileValidation::Check(*Structure, nullptr, Geometry), ESeverity::Error), 1);
	Structure->Parts.Last().Prefab.Reset();
	Structure->Parts.Last().Offset = FHhAxialCoord(2, 0);
	TestEqual(TEXT("A part without a prefab is an error"), Count(LevelTileValidation::Check(*Structure, nullptr, Geometry), ESeverity::Error), 1);
	Structure->Parts.Reset();
	TestEqual(TEXT("No parts is an error"), Count(LevelTileValidation::Check(*Structure, nullptr, Geometry), ESeverity::Error), 1);

	const ALevelTileActor* Plain = LevelTileTest::MakeTile(ELevelTileRole::Structure, ALevelTileTestPiece::StaticClass());
	TestEqual(TEXT("A Structure role on a plain tile is an error"), Count(LevelTileValidation::Check(*Plain, nullptr, Geometry), ESeverity::Error), 1);
	return true;
}

#endif
