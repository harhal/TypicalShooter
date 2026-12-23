#include "LevelTileEditor/AssetDefinition_LevelTileSet.h"

#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "LevelTileEditor/LevelTileSetAssetEditor.h"

FText UAssetDefinition_LevelTileSet::GetAssetDisplayName() const
{
	return LevelTileEditorText::Get(ELevelTileEditorText::SetAsset);
}

TSoftClassPtr<UObject> UAssetDefinition_LevelTileSet::GetAssetClass() const
{
	return ULevelTileSet::StaticClass();
}

TConstArrayView<FAssetCategoryPath> UAssetDefinition_LevelTileSet::GetAssetCategories() const
{
	static const FAssetCategoryPath Categories[] = {FAssetCategoryPath(LevelTileEditorText::Get(ELevelTileEditorText::AssetCategory))};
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
