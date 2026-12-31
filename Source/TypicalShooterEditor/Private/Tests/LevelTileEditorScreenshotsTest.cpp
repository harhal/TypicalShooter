// The set and theme editors and the blueprint windows of a wall and a core on the real grey content (LevelTiles R10-R13); in a rendering editor saves a shot of each
// window to Saved/Screenshots/WindowsEditor/LevelTileEditor_Set.png, _Theme.png, _Wall.png, _Core.png.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BlueprintEditor.h"
#include "BlueprintEditorTabs.h"
#include "Editor.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/LevelTheme.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "LevelTileEditor/LevelTileSetAssetEditor.h"
#include "LevelTileEditor/LevelThemeAssetEditor.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Tests/CoreTestContent.h"
#include "Tests/EditorWindowShot.h"
#include "Tests/TileTestContent.h"

namespace LevelTileEditorScreenshotsTest
{
	template <typename TEditor>
	TEditor* OpenWindow(UObject* Asset, const FName Name)
	{
		UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
		Editors->OpenEditorForAsset(Asset);
		IAssetEditorInstance* Instance = Asset ? Editors->FindEditorForAsset(Asset, false) : nullptr;
		return Instance && Instance->GetEditorName() == Name ? static_cast<TEditor*>(Instance) : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorScreenshotsTest, "TypicalShooter.LevelTileEditor.Screenshots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTileEditorScreenshotsTest::RunTest(const FString& Parameters)
{
	using namespace LevelTileEditorScreenshotsTest;
	ULevelTileSet* Set = LoadObject<ULevelTileSet>(nullptr, TEXT("/Game/Levels/TileSets/Common/Common/Common/DA_TileSet_GreyRooms.DA_TileSet_GreyRooms"));
	ULevelTheme* Style = LoadObject<ULevelTheme>(nullptr, TEXT("/Game/Levels/Biomes/Tier2/Foundry/Common/DA_Theme_Foundry.DA_Theme_Foundry"));
	if (!TestNotNull(TEXT("Grey set"), Set) || !TestNotNull(TEXT("Foundry theme"), Style))
	{
		return false;
	}

	FLevelTileSetAssetEditor* SetEditor = OpenWindow<FLevelTileSetAssetEditor>(Set, LevelTileEditorWindows::Get(ELevelTileEditorWindow::Set).Toolkit);
	FLevelThemeAssetEditor* StyleEditor = OpenWindow<FLevelThemeAssetEditor>(Style, LevelTileEditorWindows::Get(ELevelTileEditorWindow::Theme).Toolkit);
	if (!TestTrue(TEXT("Both open in their editors"), SetEditor && StyleEditor))
	{
		return false;
	}
	TestEqual(TEXT("The grey set lists all its tiles"), SetEditor->GetListedTiles().Num(), Set->GetTiles().Num());
	TestTrue(TEXT("... the grey set is not empty"), Set->GetTiles().Num() >= 15);
	TestTrue(TEXT("... and shows one"), SetEditor->GetSelectedTile() != nullptr);
	const ALevelStylePreview* Preview = StyleEditor->GetScene().GetStylePreview();
	TestTrue(TEXT("The foundry theme is shown on the mini layout"), Preview && Preview->GetPieces().Num() > 50);

	UObject* Wall = TileTestContent::GetPrefab(ELevelTileRole::Wall)->ClassGeneratedBy;
	UObject* Core = CoreTestContent::GetPrefab(TEXT("Conference"))->ClassGeneratedBy;
	auto CloseAll = [Set, Style, Wall, Core]
	{
		UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
		Editors->CloseAllEditorsForAsset(Set);
		Editors->CloseAllEditorsForAsset(Style);
		Editors->CloseAllEditorsForAsset(Wall);
		Editors->CloseAllEditorsForAsset(Core);
	};
	if (!FApp::CanEverRender())
	{
		CloseAll();
		return true;
	}
	// One window at a time: bring it to the front, let its realtime viewport draw, take the shot.
	UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	Editors->OpenEditorForAsset(Wall);
	Editors->OpenEditorForAsset(Core);
	for (UObject* Asset : {Wall, Core})
	{
		static_cast<FBlueprintEditor*>(Editors->FindEditorForAsset(Asset, false))->GetTabManager()->TryInvokeTab(FBlueprintEditorTabs::SCSViewportID);
	}
	const TPair<FAssetEditorToolkit*, const TCHAR*> Shots[] = {{SetEditor, TEXT("Set")}, {StyleEditor, TEXT("Theme")},
		{static_cast<FBlueprintEditor*>(Editors->FindEditorForAsset(Wall, false)), TEXT("Wall")},
		{static_cast<FBlueprintEditor*>(Editors->FindEditorForAsset(Core, false)), TEXT("Core")}};
	for (const TPair<FAssetEditorToolkit*, const TCHAR*>& Shot : Shots)
	{
		FAssetEditorToolkit* Editor = Shot.Key;
		const TCHAR* Name = Shot.Value;
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([Editor] { Editor->BringToolkitToFront(); }, 0.f));
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, Editor, Name] { EditorWindowShot::Save(*Editor, *(FString(TEXT("LevelTileEditor_")) + Name), *this); }, 1.5f));
	}
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand(CloseAll, 0.f));
	return true;
}

#endif
