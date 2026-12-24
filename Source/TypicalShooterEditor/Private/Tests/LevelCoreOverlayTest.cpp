// The tile scene (CoreEditor R4): the core's cells drawn in their roles' colours, turned with the core.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/LineBatchComponent.h"
#include "Hex/HexFaces.h"
#include "Tests/LevelTileTestPieces.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelCoreFootprint.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelTileEditor/LevelTileEditorScene.h"

namespace LevelCoreOverlayTest
{
	const FLevelPlacedTileCell* FindCell(const TArray<FLevelPlacedTileCell>& Cells, const FLevelCell& Cell)
	{
		return Cells.FindByPredicate([&Cell](const FLevelPlacedTileCell& Each) { return Each.Cell == Cell; });
	}

	/** The overlay fill whose centre (vertex 0) stands over Location. */
	const FBatchedMesh* FindFill(const ULineBatchComponent& Lines, const FVector& Location)
	{
		return Lines.BatchedMeshes.FindByPredicate([&Location](const FBatchedMesh& Mesh)
		{
			return !Mesh.MeshVerts.IsEmpty() && FVector::Dist2D(Mesh.MeshVerts[0], Location) < 1.0;
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorCoreOverlayTest, "TypicalShooter.LevelTileEditor.CoreOverlay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTileEditorCoreOverlayTest::RunTest(const FString& Parameters)
{
	using namespace LevelCoreOverlayTest;
	using ERole = ELevelTileCellRole;
	FLevelTileEditorScene Scene;
	auto Show = [&Scene](const int32 Rotation)
	{
		Scene.ShowTile(ALevelTileTestFreeCellsCore::StaticClass(), nullptr, ELevelRoomKind::BigArena, 1, Rotation);
	};
	Show(0);
	ALevelTilePreview* Preview = Scene.GetTilePreview();
	if (!TestNotNull(TEXT("The core is shown"), Preview))
	{
		return false;
	}
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const FLevelCell Right(1, 0, 0);

	const FLevelPlacedTileCell* Free = FindCell(Preview->GetCoreCells(), Right);
	TestEqual(TEXT("Every cell is shown"), Preview->GetCoreCells().Num(), 3);
	TestTrue(TEXT("The free cell to the right"), Free && Free->Role == ERole::Free);
	const FBatchedMesh* Fill = FindFill(*Preview->GetLines(), Geometry.GetCellLocation(Right));
	TestTrue(TEXT("... filled in the colour of its role"), Fill && Fill->Color == LevelTileCells::GetColor(ERole::Free).ToFColor(true));
	TestEqual(TEXT("One fill per cell"), Preview->GetLines()->BatchedMeshes.Num(), 3);

	Show(1);
	const FLevelCell Turned(LevelCoreFootprint::Rotate(FHhAxialCoord(1, 0), 1), 0);
	TestTrue(TEXT("Turned: the free cell moved with the core"), FindCell(Preview->GetCoreCells(), Turned) != nullptr);
	TestNotNull(TEXT("... and its fill too"), FindFill(*Preview->GetLines(), Geometry.GetCellLocation(Turned)));
	const AActor* Shown = Preview->GetPrefabActor();
	TestTrue(TEXT("The prefab turned as the builder turns it"),
		Shown && FMath::IsNearlyEqual(Shown->GetActorRotation().Yaw, FRotator::NormalizeAxis(FLevelGeometry::GetFaceYaw(HexFaces::FromIndex(1))), 0.1));

	TGuardValue<TArray<FLevelTileCell>> Guard(GetMutableDefault<ALevelTileTestFreeCellsCore>()->Cells, GetDefault<ALevelTileTestFreeCellsCore>()->Cells);
	GetMutableDefault<ALevelTileTestFreeCellsCore>()->Cells.Add({FHhAxialCoord(0, 1), ERole::Free});
	Show(0);
	TestEqual(TEXT("A new cell shows after a rebuild"), Preview->GetCoreCells().Num(), 4);
	return true;
}

#endif
