// The structure editor (CoreEditor R6): the structure's cells tab marks its parts, the viewport shows the parts on their
// cells facing their faces (turned with the structure), the issues list a misplaced part.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "Engine/DecalActor.h"
#include "Engine/Note.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelStructureTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelTileEditor/LevelTileAssetEditor.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "LevelTileEditor/SLevelCoreCellsPanel.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/Package.h"

namespace LevelStructurePartsTest
{
	ULevelStructureTile* MakeLaser()
	{
		using ERole = ELevelTileCellRole;
		UPackage* Package = CreatePackage(TEXT("/Temp/LevelStructurePartsTest/DA_Structure_Test"));
		ULevelStructureTile* Structure = NewObject<ULevelStructureTile>(Package, TEXT("DA_Structure_Test"), RF_Public | RF_Standalone | RF_Transactional);
		Structure->Cells = {{FHhAxialCoord(0, 0), ERole::Solid}, {FHhAxialCoord(1, 0), ERole::Free}, {FHhAxialCoord(2, 0), ERole::Solid}};
		FLevelStructurePart Emitter;
		Emitter.Prefab = ADecalActor::StaticClass();
		FLevelStructurePart Catcher;
		Catcher.Prefab = ANote::StaticClass();
		Catcher.Offset = FHhAxialCoord(2, 0);
		Catcher.Facing = 3;
		Structure->Parts = {Emitter, Catcher};
		return Structure;
	}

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
	ULevelStructureTile* Structure = MakeLaser();
	UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	Editors->OpenEditorForAsset(Structure);
	IAssetEditorInstance* Instance = Editors->FindEditorForAsset(Structure, false);
	FLevelTileAssetEditor* Editor = Instance && Instance->GetEditorName() == LevelTileEditorWindows::Get(ELevelTileEditorWindow::Tile).Toolkit ? static_cast<FLevelTileAssetEditor*>(Instance) : nullptr;
	const ALevelTilePreview* Preview = Editor ? Editor->GetScene().GetTilePreview() : nullptr;
	if (TestNotNull(TEXT("The structure opens in the tile editor"), Preview))
	{
		const TSharedPtr<SLevelCoreCellsPanel> Panel = Editor->GetCellsPanel();
		if (TestTrue(TEXT("It has the cells tab"), Panel.IsValid()))
		{
			TestTrue(TEXT("The catcher's cell shows a part facing back"), Panel->GetPartFacings(FHhAxialCoord(2, 0)) == TArray<int32>{3});
			TestTrue(TEXT("The Free cell has none"), Panel->GetPartFacings(FHhAxialCoord(1, 0)).IsEmpty());
		}
		TestTrue(TEXT("No issues"), Editor->GetIssues().IsEmpty());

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
						StandsAt(Parts[Index], ULevelStructureTile::GetPartTransform(Placed[Index], Geometry) * Preview->GetActorTransform()));
				}
			}
		};
		Check(0);
		Editor->SetCoreRotation(2);
		Check(2);

		Structure->Parts[1].Offset = FHhAxialCoord(0, 2);
		Editor->Refresh();
		TestTrue(TEXT("A part off the cells is listed"), Editor->GetIssues().ContainsByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; }));
		Structure->Parts.Pop();
		Editor->Refresh();
		TestEqual(TEXT("A removed part leaves the viewport"), Preview->GetPartActors().Num(), 1);
	}
	Editors->CloseAllEditorsForAsset(Structure);
	Structure->ClearFlags(RF_Public | RF_Standalone);
	Structure->MarkAsGarbage();
	return true;
}

#endif
