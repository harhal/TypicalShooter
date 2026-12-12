#include "LevelTileEditor/AssetDefinition_LevelTile.h"

#include "LevelGen/Tiles/LevelTile.h"
#include "LevelTileEditor/LevelTileAssetEditor.h"

#define LOCTEXT_NAMESPACE "LevelTileEditor"

FText UAssetDefinition_LevelTile::GetAssetDisplayName() const
{
	return LOCTEXT("LevelTile", "Level Tile");
}

TSoftClassPtr<UObject> UAssetDefinition_LevelTile::GetAssetClass() const
{
	return ULevelTile::StaticClass();
}

TConstArrayView<FAssetCategoryPath> UAssetDefinition_LevelTile::GetAssetCategories() const
{
	static const FAssetCategoryPath Categories[] = {FAssetCategoryPath(LOCTEXT("LevelGen", "Level Generation"))};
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

#undef LOCTEXT_NAMESPACE
