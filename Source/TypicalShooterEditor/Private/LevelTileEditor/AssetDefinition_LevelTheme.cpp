#include "LevelTileEditor/AssetDefinition_LevelTheme.h"

#include "LevelGen/LevelTheme.h"
#include "LevelTileEditor/LevelThemeAssetEditor.h"

#define LOCTEXT_NAMESPACE "LevelTileEditor"

FText UAssetDefinition_LevelTheme::GetAssetDisplayName() const
{
	return LOCTEXT("LevelTheme", "Level Theme");
}

TSoftClassPtr<UObject> UAssetDefinition_LevelTheme::GetAssetClass() const
{
	return ULevelTheme::StaticClass();
}

TConstArrayView<FAssetCategoryPath> UAssetDefinition_LevelTheme::GetAssetCategories() const
{
	static const FAssetCategoryPath Categories[] = {FAssetCategoryPath(LOCTEXT("LevelGen", "Level Generation"))};
	return Categories;
}

EAssetCommandResult UAssetDefinition_LevelTheme::OpenAssets(const FAssetOpenArgs& OpenArgs) const
{
	for (ULevelTheme* Theme : OpenArgs.LoadObjects<ULevelTheme>())
	{
		const TSharedRef<FLevelThemeAssetEditor> Editor = MakeShared<FLevelThemeAssetEditor>();
		Editor->InitEditor(OpenArgs.GetToolkitMode(), OpenArgs.ToolkitHost, Theme);
	}
	return EAssetCommandResult::Handled;
}

#undef LOCTEXT_NAMESPACE
