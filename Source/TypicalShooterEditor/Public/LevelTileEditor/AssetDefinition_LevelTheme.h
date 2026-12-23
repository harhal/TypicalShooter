// Opens level themes in their own asset editor (LevelTiles R13).

#pragma once

#include "CoreMinimal.h"
#include "AssetDefinitionDefault.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "AssetDefinition_LevelTheme.generated.h"

UCLASS()
class UAssetDefinition_LevelTheme : public UAssetDefinitionDefault
{
	GENERATED_BODY()

public:
	virtual FText GetAssetDisplayName() const override;
	virtual TSoftClassPtr<UObject> GetAssetClass() const override;
	virtual FLinearColor GetAssetColor() const override { return ULevelTileEditorSettings::Get().AssetColor; }
	virtual TConstArrayView<FAssetCategoryPath> GetAssetCategories() const override;
	virtual EAssetCommandResult OpenAssets(const FAssetOpenArgs& OpenArgs) const override;
};
