// Tests for the asset editor windows of level tiles (LevelTiles R10, R11).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "Tests/ChamferTestContent.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelTileEditor/LevelTileAssetEditor.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/Package.h"

namespace LevelTileEditorWindowTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** A tile asset in a temporary package (an asset editor opens only assets). */
	ULevelTile* MakeTileAsset(const TCHAR* Name)
	{
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/LevelTileEditorTest/%s"), Name));
		ULevelTile* Tile = NewObject<ULevelTile>(Package, Name, RF_Public | RF_Standalone | RF_Transactional);
		Tile->Role = ELevelTileRole::ChamferCorner;
		Tile->Prefab = ChamferTestContent::GetPlain();
		return Tile;
	}

	void Discard(UObject* Asset)
	{
		GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->CloseAllEditorsForAsset(Asset);
		Asset->ClearFlags(RF_Public | RF_Standalone);
		Asset->MarkAsGarbage();
	}

	/** Sets Role the way the details panel does (pre / post edit change). */
	void EditRole(ULevelTile& Tile, const ELevelTileRole Role)
	{
		FProperty* Property = ULevelTile::StaticClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(ULevelTile, Role));
		Tile.PreEditChange(Property);
		Tile.Role = Role;
		FPropertyChangedEvent Event(Property, EPropertyChangeType::ValueSet);
		Tile.PostEditChangeProperty(Event);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorTileEditorOpensTest, "TypicalShooter.LevelTileEditor.TileEditorOpens", LevelTileEditorWindowTest::Flags)
bool FLevelTileEditorTileEditorOpensTest::RunTest(const FString& Parameters)
{
	using namespace LevelTileEditorWindowTest;
	ULevelTile* Tile = MakeTileAsset(TEXT("DA_Tile_EditorOpens"));
	UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	TestTrue(TEXT("The tile opens"), Editors->OpenEditorForAsset(Tile));

	IAssetEditorInstance* Instance = Editors->FindEditorForAsset(Tile, false);
	const bool bOurs = Instance && Instance->GetEditorName() == LevelTileEditorWindows::Get(ELevelTileEditorWindow::Tile).Toolkit;
	TestTrue(TEXT("... in the tile editor, not the generic data asset editor"), bOurs);
	if (!bOurs)
	{
		Discard(Tile);
		return false;
	}
	FLevelTileAssetEditor* Editor = static_cast<FLevelTileAssetEditor*>(Instance);
	for (const FName Tab : {LevelTileEditorWindows::GetId(ELevelTileEditorTab::Viewport), LevelTileEditorWindows::GetId(ELevelTileEditorTab::Details), LevelTileEditorWindows::GetId(ELevelTileEditorTab::Issues)})
	{
		TestTrue(FString::Printf(TEXT("Tab %s is open"), *Tab.ToString()), Editor->GetTabManager()->FindExistingLiveTab(FTabId(Tab)).IsValid());
	}
	const ALevelTilePreview* Preview = Editor->GetScene().GetTilePreview();
	TestTrue(TEXT("The viewport shows the tile's prefab"), Preview && Preview->GetPrefabActor() && Preview->GetPrefabActor()->IsA(ChamferTestContent::GetPlain()));
	TestTrue(TEXT("No issues"), Editor->GetIssues().IsEmpty());

	EditRole(*Tile, ELevelTileRole::Floor);
	TestFalse(TEXT("An edit rebuilds the issues: a chamfer is no floor"), Editor->GetIssues().IsEmpty());
	TestTrue(TEXT("... in the editor's issue list"), Editor->GetShownIssueCount() == Editor->GetIssues().Num());

	Discard(Tile);
	return true;
}

#endif
