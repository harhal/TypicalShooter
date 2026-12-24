// The three asset editors on the real grey content (LevelTiles R10-R13); in a rendering editor saves a shot of each
// window to Saved/Screenshots/WindowsEditor/LevelTileEditor_Tile.png, _Set.png, _Style.png, _Core.png.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/LevelTheme.h"
#include "LevelTileEditor/LevelTileAssetEditor.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "LevelTileEditor/LevelTileSetAssetEditor.h"
#include "LevelTileEditor/LevelThemeAssetEditor.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/SWindow.h"

namespace LevelTileEditorScreenshotsTest
{
	template <typename TEditor>
	TEditor* Open(UObject* Asset, const FName Name)
	{
		UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
		Editors->OpenEditorForAsset(Asset);
		IAssetEditorInstance* Instance = Asset ? Editors->FindEditorForAsset(Asset, false) : nullptr;
		return Instance && Instance->GetEditorName() == Name ? static_cast<TEditor*>(Instance) : nullptr;
	}

	void SaveShot(FLevelTileEditorToolkit& Editor, const TCHAR* Name, FAutomationTestBase& Test)
	{
		const TSharedPtr<SDockTab> Owner = Editor.GetTabManager()->GetOwnerTab();
		const TSharedPtr<SWindow> Window = Owner ? Owner->GetParentWindow() : nullptr;
		TArray<FColor> Colors;
	FIntVector Size = FIntVector::ZeroValue;
		if (!Window || !FSlateApplication::Get().TakeScreenshot(Window.ToSharedRef(), Colors, Size))
		{
			Test.AddWarning(FString::Printf(TEXT("No shot of %s"), Name));
			return;
		}
		for (FColor& Color : Colors)
		{
			Color.A = 255;
		}
		TArray64<uint8> Png;
		FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Colors, Png);
		const FString Dir = FPaths::ScreenShotDir();
		IFileManager::Get().MakeDirectory(*Dir, true);
		const FString File = Dir / FString::Printf(TEXT("LevelTileEditor_%s.png"), Name);
		if (FFileHelper::SaveArrayToFile(Png, *File))
		{
			Test.AddInfo(FString::Printf(TEXT("Saved %s"), *File));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorScreenshotsTest, "TypicalShooter.LevelTileEditor.Screenshots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTileEditorScreenshotsTest::RunTest(const FString& Parameters)
{
	using namespace LevelTileEditorScreenshotsTest;
	ULevelTile* Tile = LoadObject<ULevelTile>(nullptr, TEXT("/Game/Levels/Tiles/Common/Common/Common/DA_Tile_Ramp.DA_Tile_Ramp"));
	ULevelTileSet* Set = LoadObject<ULevelTileSet>(nullptr, TEXT("/Game/Levels/TileSets/Common/Common/Common/DA_TileSet_GreyRooms.DA_TileSet_GreyRooms"));
	ULevelCoreTile* Core = LoadObject<ULevelCoreTile>(nullptr, TEXT("/Game/Levels/Tiles/Common/Common/Common/DA_Core_Conference.DA_Core_Conference"));
	ULevelTheme* Style = LoadObject<ULevelTheme>(nullptr, TEXT("/Game/Levels/Biomes/Tier2/Foundry/Common/DA_Theme_Foundry.DA_Theme_Foundry"));
	if (!TestNotNull(TEXT("Grey ramp tile"), Tile) || !TestNotNull(TEXT("Grey set"), Set) || !TestNotNull(TEXT("Foundry theme"), Style)
		|| !TestNotNull(TEXT("Grey conference core"), Core))
	{
		return false;
	}

	FLevelTileAssetEditor* TileEditor = Open<FLevelTileAssetEditor>(Tile, LevelTileEditorWindows::Get(ELevelTileEditorWindow::Tile).Toolkit);
	FLevelTileSetAssetEditor* SetEditor = Open<FLevelTileSetAssetEditor>(Set, LevelTileEditorWindows::Get(ELevelTileEditorWindow::Set).Toolkit);
	FLevelThemeAssetEditor* StyleEditor = Open<FLevelThemeAssetEditor>(Style, LevelTileEditorWindows::Get(ELevelTileEditorWindow::Theme).Toolkit);
	FLevelTileAssetEditor* CoreEditor = Open<FLevelTileAssetEditor>(Core, LevelTileEditorWindows::Get(ELevelTileEditorWindow::Tile).Toolkit);
	if (!TestTrue(TEXT("All four open in their editors"), TileEditor && SetEditor && StyleEditor && CoreEditor))
	{
		return false;
	}
	TestTrue(TEXT("The grey ramp has no issues"), TileEditor->GetIssues().IsEmpty());
	TestEqual(TEXT("The grey set lists all its tiles"), SetEditor->GetListedTiles().Num(), Set->GetTiles().Num());
	TestTrue(TEXT("... the grey set is not empty"), Set->GetTiles().Num() >= 15);
	TestTrue(TEXT("... and shows one"), SetEditor->GetSelectedTile() != nullptr);
	const ALevelStylePreview* Preview = StyleEditor->GetScene().GetStylePreview();
	TestTrue(TEXT("The foundry theme is shown on the mini layout"), Preview && Preview->GetPieces().Num() > 50);

	TestTrue(TEXT("The core shows its cells"), CoreEditor->GetCellsPanel().IsValid());

	auto CloseAll = [Tile, Set, Style, Core]
	{
		UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
		Editors->CloseAllEditorsForAsset(Tile);
		Editors->CloseAllEditorsForAsset(Set);
		Editors->CloseAllEditorsForAsset(Style);
		Editors->CloseAllEditorsForAsset(Core);
	};
	if (!FApp::CanEverRender())
	{
		CloseAll();
		return true;
	}
	// One window at a time: bring it to the front, let its realtime viewport draw, take the shot.
	const TPair<FLevelTileEditorToolkit*, const TCHAR*> Shots[] = {{TileEditor, TEXT("Tile")}, {SetEditor, TEXT("Set")}, {StyleEditor, TEXT("Theme")}, {CoreEditor, TEXT("Core")}};
	for (const TPair<FLevelTileEditorToolkit*, const TCHAR*>& Shot : Shots)
	{
		FLevelTileEditorToolkit* Editor = Shot.Key;
		const TCHAR* Name = Shot.Value;
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([Editor] { Editor->BringToolkitToFront(); }, 0.f));
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, Editor, Name] { SaveShot(*Editor, Name, *this); }, 1.5f));
	}
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand(CloseAll, 0.f));
	return true;
}

#endif
