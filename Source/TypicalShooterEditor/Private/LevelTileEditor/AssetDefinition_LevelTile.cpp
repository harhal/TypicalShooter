#include "LevelTileEditor/AssetDefinition_LevelTile.h"

#include "LevelGen/Tiles/LevelTile.h"
#include "LevelTileEditor/LevelTileAssetEditor.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"

FText UAssetDefinition_LevelTile::GetAssetDisplayName() const
{
	return LevelTileEditorText::Get(ELevelTileEditorText::TileAsset);
}

TSoftClassPtr<UObject> UAssetDefinition_LevelTile::GetAssetClass() const
{
	return ULevelTile::StaticClass();
}

TConstArrayView<FAssetCategoryPath> UAssetDefinition_LevelTile::GetAssetCategories() const
{
	static const FAssetCategoryPath Categories[] = {FAssetCategoryPath(LevelTileEditorText::Get(ELevelTileEditorText::AssetCategory))};
	return Categories;
}

EAssetCommandResult UAssetDefinition_LevelTile::OpenAssets(const FAssetOpenArgs& OpenArgs) const
{
	for (ULevelTile* Tile : OpenArgs.LoadObjects<ULevelTile>())
	{
		const TSharedRef<FLevelTileAssetEditor> Editor = MakeShared<FLevelTileAssetEditor>();
		Editor->InitEditor(OpenArgs.GetToolkitMode(), OpenArgs.ToolkitHost, Tile);
	}
	return EAssetCommandResult::Handled;
}
