#include "LevelTileEditor/LevelTileStyleAssetEditor.h"

#include "LevelGen/Tiles/LevelTileStyle.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTilePrefabs.h"

#define LOCTEXT_NAMESPACE "LevelTileEditor"

const FName FLevelTileStyleAssetEditor::ToolkitName(TEXT("LevelTileStyleAssetEditor"));

ULevelTileStyle* FLevelTileStyleAssetEditor::GetStyle() const
{
	return Cast<ULevelTileStyle>(GetAsset());
}

FText FLevelTileStyleAssetEditor::GetBaseToolkitName() const
{
	return LOCTEXT("StyleEditor", "Level Tile Style Editor");
}

void FLevelTileStyleAssetEditor::ShowAsset(FLevelTileEditorScene& InScene)
{
	InScene.ShowStyle(GetStyle(), LevelTilePrefabs::GetTemplateSet(), nullptr);
}

#undef LOCTEXT_NAMESPACE
