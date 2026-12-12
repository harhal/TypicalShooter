#include "LevelTileEditor/AssetDefinition_LevelTileSet.h"

#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelTileEditor/LevelTileSetAssetEditor.h"

#define LOCTEXT_NAMESPACE "LevelTileEditor"

FText UAssetDefinition_LevelTileSet::GetAssetDisplayName() const
{
	return LOCTEXT("LevelTileSet", "Level Tile Set");
}

TSoftClassPtr<UObject> UAssetDefinition_LevelTileSet::GetAssetClass() const
{
	return ULevelTileSet::StaticClass();
}

TConstArrayView<FAssetCategoryPath> UAssetDefinition_LevelTileSet::GetAssetCategories() const
{
	static const FAssetCategoryPath Categories[] = {FAssetCategoryPath(LOCTEXT("LevelGen", "Level Generation"))};
	return Categories;
}

EAssetCommandResult UAssetDefinition_LevelTileSet::OpenAssets(const FAssetOpenArgs& OpenArgs) const
{
	for (ULevelTileSet* Set : OpenArgs.LoadObjects<ULevelTileSet>())
	{
		const TSharedRef<FLevelTileSetAssetEditor> Editor = MakeShared<FLevelTileSetAssetEditor>();
		Editor->InitEditor(OpenArgs.GetToolkitMode(), OpenArgs.ToolkitHost, Set);
	}
	return EAssetCommandResult::Handled;
}

#undef LOCTEXT_NAMESPACE
