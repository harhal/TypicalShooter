#include "LevelTileEditor/LevelThemeAssetEditor.h"

#include "LevelGen/LevelTheme.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTilePrefabs.h"

#define LOCTEXT_NAMESPACE "LevelTileEditor"

const FName FLevelThemeAssetEditor::ToolkitName(TEXT("LevelThemeAssetEditor"));

ULevelTheme* FLevelThemeAssetEditor::GetTheme() const
{
	return Cast<ULevelTheme>(GetAsset());
}

FText FLevelThemeAssetEditor::GetBaseToolkitName() const
{
	return LOCTEXT("ThemeEditor", "Level Theme Editor");
}

void FLevelThemeAssetEditor::ShowAsset(FLevelTileEditorScene& InScene)
{
	InScene.ShowTheme(GetTheme(), LevelTilePrefabs::GetTemplateSet(), nullptr);
}

#undef LOCTEXT_NAMESPACE
