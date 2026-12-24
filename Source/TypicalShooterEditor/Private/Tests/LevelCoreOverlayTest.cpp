// The core editor's viewport (CoreEditor R4): the core's cells drawn in their roles' colours, turned with the core.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/LineBatchComponent.h"
#include "Editor.h"
#include "Hex/HexFaces.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "Tests/CoreTestContent.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelCoreFootprint.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelTileEditor/LevelTileAssetEditor.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/Package.h"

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
	UPackage* Package = CreatePackage(TEXT("/Temp/LevelCoreOverlayTest/DA_Core_Overlay"));
	ULevelCoreTile* Core = NewObject<ULevelCoreTile>(Package, TEXT("DA_Core_Overlay"), RF_Public | RF_Standalone | RF_Transactional);
	Core->Prefab = CoreTestContent::GetPrefab(TEXT("Pedestal"));
	Core->Cells = {{FHhAxialCoord(0, 0), ERole::Solid}, {FHhAxialCoord(1, 0), ERole::Cover}};

	UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	Editors->OpenEditorForAsset(Core);
	IAssetEditorInstance* Instance = Editors->FindEditorForAsset(Core, false);
	FLevelTileAssetEditor* Editor = Instance && Instance->GetEditorName() == LevelTileEditorWindows::Get(ELevelTileEditorWindow::Tile).Toolkit ? static_cast<FLevelTileAssetEditor*>(Instance) : nullptr;
	ALevelTilePreview* Preview = Editor ? Editor->GetScene().GetTilePreview() : nullptr;
	if (TestNotNull(TEXT("The core shows in the tile editor"), Preview))
	{
		const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
		const FLevelCell Right(1, 0, 0);

		const FLevelPlacedTileCell* Cover = FindCell(Preview->GetCoreCells(), Right);
		TestEqual(TEXT("Both cells are shown"), Preview->GetCoreCells().Num(), 2);
		TestTrue(TEXT("The cover cell to the right"), Cover && Cover->Role == ERole::Cover);
		const FBatchedMesh* Fill = FindFill(*Preview->GetLines(), Geometry.GetCellLocation(Right));
		TestTrue(TEXT("... filled in the cover colour"), Fill && Fill->Color == LevelTileCells::GetColor(ERole::Cover).ToFColor(true));
		TestEqual(TEXT("One fill per cell"), Preview->GetLines()->BatchedMeshes.Num(), 2);

		Editor->SetCoreRotation(1);
		TestEqual(TEXT("The editor keeps the rotation"), Editor->CoreRotation, 1);
		const FLevelCell Turned(LevelCoreFootprint::Rotate(FHhAxialCoord(1, 0), 1), 0);
		TestTrue(TEXT("Turned: the cover cell moved with the core"), FindCell(Preview->GetCoreCells(), Turned) != nullptr);
		TestNotNull(TEXT("... and its fill too"), FindFill(*Preview->GetLines(), Geometry.GetCellLocation(Turned)));
		const AActor* Shown = Preview->GetPrefabActor();
		TestTrue(TEXT("The prefab turned as the builder turns it"),
			Shown && FMath::IsNearlyEqual(Shown->GetActorRotation().Yaw, FRotator::NormalizeAxis(FLevelGeometry::GetFaceYaw(HexFaces::FromIndex(1))), 0.1));

		Core->Cells.Add({FHhAxialCoord(0, 1), ERole::Free});
		Editor->Refresh();
		TestEqual(TEXT("A new cell shows after a rebuild"), Preview->GetCoreCells().Num(), 3);
	}

	Editors->CloseAllEditorsForAsset(Core);
	Core->ClearFlags(RF_Public | RF_Standalone);
	Core->MarkAsGarbage();
	return true;
}

#endif
