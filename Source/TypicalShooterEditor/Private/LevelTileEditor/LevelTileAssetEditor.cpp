#include "LevelTileEditor/LevelTileAssetEditor.h"

#include "LevelGen/Tiles/LevelTile.h"
#include "LevelTileEditor/LevelTileEditorScene.h"

#define LOCTEXT_NAMESPACE "LevelTileEditor"

const FName FLevelTileAssetEditor::ToolkitName(TEXT("LevelTileAssetEditor"));

ULevelTile* FLevelTileAssetEditor::GetTile() const
{
	return Cast<ULevelTile>(GetAsset());
}

FText FLevelTileAssetEditor::GetBaseToolkitName() const
{
	return LOCTEXT("TileEditor", "Level Tile Editor");
}

void FLevelTileAssetEditor::ShowAsset(FLevelTileEditorScene& InScene)
{
	InScene.ShowTile(GetTile(), nullptr, RoomKind, Layers);
}

#undef LOCTEXT_NAMESPACE
