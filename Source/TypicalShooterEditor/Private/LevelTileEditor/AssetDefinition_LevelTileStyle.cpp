#include "LevelTileEditor/AssetDefinition_LevelTileStyle.h"

#include "LevelGen/Tiles/LevelTileStyle.h"
#include "LevelTileEditor/LevelTileStyleAssetEditor.h"

#define LOCTEXT_NAMESPACE "LevelTileEditor"

FText UAssetDefinition_LevelTileStyle::GetAssetDisplayName() const
{
	return LOCTEXT("LevelTileStyle", "Level Tile Style");
}

TSoftClassPtr<UObject> UAssetDefinition_LevelTileStyle::GetAssetClass() const
{
	return ULevelTileStyle::StaticClass();
}

TConstArrayView<FAssetCategoryPath> UAssetDefinition_LevelTileStyle::GetAssetCategories() const
{
	static const FAssetCategoryPath Categories[] = {FAssetCategoryPath(LOCTEXT("LevelGen", "Level Generation"))};
	return Categories;
}

EAssetCommandResult UAssetDefinition_LevelTileStyle::OpenAssets(const FAssetOpenArgs& OpenArgs) const
{
	for (ULevelTileStyle* Style : OpenArgs.LoadObjects<ULevelTileStyle>())
	{
		const TSharedRef<FLevelTileStyleAssetEditor> Editor = MakeShared<FLevelTileStyleAssetEditor>();
		Editor->InitEditor(OpenArgs.GetToolkitMode(), OpenArgs.ToolkitHost, Style);
	}
	return EAssetCommandResult::Handled;
}

#undef LOCTEXT_NAMESPACE
