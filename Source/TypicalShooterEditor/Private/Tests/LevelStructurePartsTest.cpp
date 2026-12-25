// The structure editor (CoreEditor R6): the structure's cells tab marks its parts, the viewport shows the parts on their
// cells facing their faces (turned with the structure), the issues list a misplaced part.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/SLevelCoreCellsPanel.h"
#include "Tests/LevelTileTestPieces.h"

namespace LevelStructurePartsTest
{
	bool StandsAt(const AActor* Actor, const FTransform& Expected)
	{
		return Actor && Actor->GetActorLocation().Equals(Expected.GetLocation(), 1.0)
			&& FMath::IsNearlyEqual(FRotator::NormalizeAxis(Actor->GetActorRotation().Yaw - Expected.Rotator().Yaw), 0.0, 0.5);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorStructurePartsTest, "TypicalShooter.LevelTileEditor.StructureParts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTileEditorStructurePartsTest::RunTest(const FString& Parameters)
{
	using namespace LevelStructurePartsTest;
	ALevelStructureTileActor* Structure = GetMutableDefault<ALevelTileTestLaser>();
	const TSharedRef<SLevelCoreCellsPanel> Panel = SNew(SLevelCoreCellsPanel).Core(Structure);
	TestTrue(TEXT("The catcher's cell shows a part facing back"), Panel->GetPartFacings(FHhAxialCoord(2, 0)) == TArray<int32>{3});
	TestTrue(TEXT("The Free cell has none"), Panel->GetPartFacings(FHhAxialCoord(1, 0)).IsEmpty());

	FLevelTileEditorScene Scene;
	auto Show = [&Scene](const int32 Rotation)
	{
		Scene.ShowTile(ALevelTileTestLaser::StaticClass(), nullptr, ELevelRoomKind::BigArena, 1, Rotation);
	};
	Show(0);
	const ALevelTilePreview* Preview = Scene.GetTilePreview();
	if (!TestNotNull(TEXT("The structure is shown"), Preview))
	{
		return false;
	}
	TestTrue(TEXT("No issues"), Scene.GetIssues().IsEmpty());

	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	auto Check = [&](const int32 Rotation)
	{
		const TArray<AActor*> Parts = Preview->GetPartActors();
		const TArray<FLevelStructurePartPlacement> Placed = Structure->PlaceParts(FLevelCell(0, 0, 0), Rotation);
		if (TestEqual(FString::Printf(TEXT("Rotation %d: both parts shown"), Rotation), Parts.Num(), 2))
		{
			for (int32 Index = 0; Index < 2; ++Index)
			{
				TestTrue(FString::Printf(TEXT("Rotation %d: part %d on its cell, facing its face"), Rotation, Index),
					StandsAt(Parts[Index], ALevelStructureTileActor::GetPartTransform(Placed[Index], Geometry) * Preview->GetActorTransform()));
			}
		}
	};
	Check(0);
	Show(2);
	Check(2);

	const TArray<FLevelStructurePart> Own = Structure->Parts;
	Structure->Parts[1].Offset = FHhAxialCoord(0, 2);
	Show(0);
	TestTrue(TEXT("A part off the cells is an error"), Scene.GetIssues().ContainsByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; }));
	Structure->Parts.Pop();
	Show(0);
	TestEqual(TEXT("A removed part leaves the viewport"), Preview->GetPartActors().Num(), 1);
	Structure->Parts = Own;
	return true;
}

#endif
