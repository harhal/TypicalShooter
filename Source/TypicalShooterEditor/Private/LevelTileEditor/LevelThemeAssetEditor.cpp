#include "LevelTileEditor/LevelThemeAssetEditor.h"

#include "LevelGen/LevelTheme.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTilePrefabs.h"

ULevelTheme* FLevelThemeAssetEditor::GetTheme() const
{
	return Cast<ULevelTheme>(GetAsset());
}

void FLevelThemeAssetEditor::ShowAsset(FLevelTileEditorScene& InScene)
{
	InScene.ShowTheme(GetTheme(), LevelTilePrefabs::GetTemplateSet(), nullptr);
}
