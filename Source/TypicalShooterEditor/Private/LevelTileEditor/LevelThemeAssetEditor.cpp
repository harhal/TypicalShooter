#include "LevelTileEditor/LevelThemeAssetEditor.h"

#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelTileEditor/LevelTileEditorScene.h"

ULevelTheme* FLevelThemeAssetEditor::GetTheme() const
{
	return Cast<ULevelTheme>(GetAsset());
}

void FLevelThemeAssetEditor::ShowAsset(FLevelTileEditorScene& InScene)
{
	InScene.ShowTheme(GetTheme(), ULevelGenSettings::Get().TemplateTileSet.LoadSynchronous(), nullptr);
}
