// The blueprint window of a tile (TileActor R7, R8): the lines the workshop's preview shows, around the actor at the origin,
// the tile's issues and the cells of its class.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BlueprintEditor.h"
#include "Components/LineBatchComponent.h"
#include "Editor.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelTileEditor/LevelCoreCellsEdit.h"
#include "LevelTileEditor/LevelTileBlueprintEditor.h"
#include "LevelTileEditor/LevelTileBlueprintPreview.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Tests/ChamferTestContent.h"
#include "Tests/CoreTestContent.h"
#include "Tests/LevelTileTestPieces.h"
#include "Tests/TileTestContent.h"

namespace LevelTileBlueprintPreviewTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** A blueprint window, closed at the end. */
	struct FWindow
	{
		explicit FWindow(UBlueprint* InBlueprint)
			: Blueprint(InBlueprint)
		{
			UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
			Editors->OpenEditorForAsset(Blueprint);
			Editor = static_cast<FBlueprintEditor*>(Editors->FindEditorForAsset(Blueprint, false));
			Preview = LevelTileBlueprintEditor::FindPreview(*Blueprint);
			ShowActor();
			if (Preview)
			{
				Preview->Refresh();
			}
		}

		/** Makes the preview actor, as the painted viewport does by itself. */
		void ShowActor() const { Editor->UpdatePreviewActor(Blueprint, true); }

		~FWindow()
		{
			Preview.Reset();
			GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->CloseAllEditorsForAsset(Blueprint);
		}

		bool HasTab(const ELevelTileEditorTab Tab) const { return Editor->GetTabManager()->HasTabSpawner(LevelTileEditorWindows::GetId(Tab)); }

		UBlueprint* Blueprint = nullptr;
		FBlueprintEditor* Editor = nullptr;
		TSharedPtr<FLevelTileBlueprintPreview> Preview;
	};

	/** A blueprint of its own, a child of Parent, thrown away with the test. */
	UBlueprint* MakeChild(UClass* Parent, const TCHAR* Name)
	{
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/LevelTileBlueprintPreviewTest/%s"), Name));
		UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(Parent, Package, Name, BPTYPE_Normal);
		Blueprint->bForceFullEditor = true;
		return Blueprint;
	}

	void Discard(UBlueprint* Blueprint)
	{
		Blueprint->GetPackage()->SetDirtyFlag(false);
		Blueprint->ClearFlags(RF_Public | RF_Standalone);
		Blueprint->MarkAsGarbage();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorBlueprintPreviewTest, "TypicalShooter.LevelTileEditor.BlueprintPreview", LevelTileBlueprintPreviewTest::Flags)
bool FLevelTileEditorBlueprintPreviewTest::RunTest(const FString& Parameters)
{
	using namespace LevelTileBlueprintPreviewTest;
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	for (UClass* Class : {TileTestContent::GetPrefab(ELevelTileRole::Wall), ChamferTestContent::GetPlain(), CoreTestContent::GetPrefab(TEXT("Ritual"))})
	{
		const FString What = Class->GetName();
		const FWindow Window(CastChecked<UBlueprint>(Class->ClassGeneratedBy));
		FLevelTileEditorScene Scene;
		Scene.ShowTile(Class, nullptr, ELevelRoomKind::Corridor, 1);
		if (!TestTrue(What + TEXT(": its window has the preview"), Window.Preview.IsValid()))
		{
			continue;
		}
		TestNotNull(What + TEXT(": its actor is shown"), Window.Editor->GetPreviewActor());
		TestTrue(What + TEXT(": no issues"), Window.Preview->GetIssues().IsEmpty());
		const TArray<FBatchedLine>& Lines = Window.Preview->GetLines()->BatchedLines;
		const TArray<FBatchedLine>& Expected = Scene.GetTilePreview()->GetLines()->BatchedLines;
		if (!TestEqual(What + TEXT(": as many lines as in the workshop"), Lines.Num(), Expected.Num()) || !TestTrue(What + TEXT(": some"), !Lines.IsEmpty()))
		{
			continue;
		}
		const FTransform Placement = LevelTilePreviewLines::GetPlacement(Window.Preview->GetTile(), Window.Preview->GetView(), Geometry);
		int32 Same = 0;
		for (int32 Index = 0; Index < Lines.Num(); ++Index)
		{
			Same += Placement.TransformPosition(Lines[Index].Start).Equals(Expected[Index].Start, 0.1)
				&& Lines[Index].Color == Expected[Index].Color ? 1 : 0;
		}
		TestEqual(What + TEXT(": the same lines, seen from the tile"), Same, Lines.Num());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorBlueprintRefreshTest, "TypicalShooter.LevelTileEditor.BlueprintRefresh", LevelTileBlueprintPreviewTest::Flags)
bool FLevelTileEditorBlueprintRefreshTest::RunTest(const FString& Parameters)
{
	using namespace LevelTileBlueprintPreviewTest;
	UBlueprint* Blueprint = MakeChild(TileTestContent::GetPrefab(ELevelTileRole::Wall), TEXT("BP_RefreshTest"));
	{
		const FWindow Window(Blueprint);
		if (!TestTrue(TEXT("The window has the preview"), Window.Preview.IsValid()))
		{
			return false;
		}
		TestFalse(TEXT("Just shown"), Window.Preview->IsStale());
		AActor* Shown = Window.Editor->GetPreviewActor();
		if (TestNotNull(TEXT("The window shows its actor"), Shown))
		{
			Shown->RerunConstructionScripts();
			TestTrue(TEXT("A rebuilt actor is drawn again"), Window.Preview->IsStale());
			Window.Preview->Refresh();
		}

		ALevelTileActor* Tile = Window.Preview->GetTile();
		Tile->TileRole = ELevelTileRole::Floor;
		FPropertyChangedEvent Event(ALevelTileActor::StaticClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(ALevelTileActor, TileRole)), EPropertyChangeType::ValueSet);
		Tile->PostEditChangeProperty(Event);
		TestTrue(TEXT("So is one with another role"), Window.Preview->IsStale());
		Window.Preview->Refresh();
		TestTrue(TEXT("A wall as a floor is an error"), Window.Preview->GetIssues().ContainsByPredicate(
			[](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; }));

		Tile->TileRole = ELevelTileRole::Wall;
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		Window.ShowActor();
		TestTrue(TEXT("And a compiled one"), Window.Preview->IsStale());
	}
	Discard(Blueprint);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorBlueprintTabsTest, "TypicalShooter.LevelTileEditor.BlueprintTabs", LevelTileBlueprintPreviewTest::Flags)
bool FLevelTileEditorBlueprintTabsTest::RunTest(const FString& Parameters)
{
	using namespace LevelTileBlueprintPreviewTest;
	{
		const FWindow Wall(CastChecked<UBlueprint>(TileTestContent::GetPrefab(ELevelTileRole::Wall)->ClassGeneratedBy));
		if (!TestTrue(TEXT("The wall's window has the preview"), Wall.Preview.IsValid()))
		{
			return false;
		}
		TestTrue(TEXT("A tile has the issues"), Wall.HasTab(ELevelTileEditorTab::Issues));
		TestFalse(TEXT("... no cells"), Wall.HasTab(ELevelTileEditorTab::Cells));
	}
	UBlueprint* Blueprint = MakeChild(CoreTestContent::GetPrefab(TEXT("Ritual")), TEXT("BP_TabsTest"));
	{
		const FWindow Core(Blueprint);
		if (!TestTrue(TEXT("The core's window has the preview"), Core.Preview.IsValid()))
		{
			return false;
		}
		TestTrue(TEXT("A core has the issues"), Core.HasTab(ELevelTileEditorTab::Issues));
		TestTrue(TEXT("... and the cells"), Core.HasTab(ELevelTileEditorTab::Cells));

		FLevelTilePreviewView View = Core.Preview->GetView();
		const FVector Before = Core.Preview->GetLines()->BatchedLines[0].Start;
		View.CoreRotation = 1;
		Core.Preview->SetView(View);
		TestFalse(TEXT("A turned core stands on other cells"), Core.Preview->GetLines()->BatchedLines[0].Start.Equals(Before, 1.0));

		const int32 Fills = Core.Preview->GetLines()->BatchedMeshes.Num();
		TestTrue(TEXT("A cell is painted into the class"), LevelCoreCellsEdit::Paint(*CastChecked<ALevelCellsTileActor>(Core.Preview->GetTile()), FHhAxialCoord(3, 0), ELevelTileCellRole::Free));
		TestTrue(TEXT("... drawn again"), Core.Preview->IsStale());
		Core.Preview->Refresh();
		TestEqual(TEXT("... with one cell more"), Core.Preview->GetLines()->BatchedMeshes.Num(), Fills + 1);
		TestTrue(TEXT("The blueprint is to be saved"), Blueprint->GetPackage()->IsDirty());
	}
	{
		const FWindow Structure(MakeChild(ALevelTileTestLaser::StaticClass(), TEXT("BP_PartsTest")));
		if (TestTrue(TEXT("The structure's window has the preview"), Structure.Preview.IsValid()))
		{
			TestEqual(TEXT("A structure is shown with its parts"), Structure.Preview->GetPartActors().Num(), 2);
		}
	}
	Discard(Blueprint);
	return true;
}

#endif
