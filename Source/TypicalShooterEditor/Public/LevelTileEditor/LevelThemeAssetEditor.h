// The asset editor of a level theme (LevelTiles R13, BiomeSettings R4): the mini layout of the template set in the theme, its issues.

#pragma once

#include "CoreMinimal.h"
#include "LevelTileEditor/LevelTileEditorToolkit.h"

class ULevelTheme;

class TYPICALSHOOTEREDITOR_API FLevelThemeAssetEditor : public FLevelTileEditorToolkit
{
public:
	static const FName ToolkitName;

	ULevelTheme* GetTheme() const;

	virtual FName GetToolkitFName() const override { return ToolkitName; }
	virtual FText GetBaseToolkitName() const override;

protected:
	virtual void ShowAsset(FLevelTileEditorScene& InScene) override;
	virtual FName GetLayoutName() const override { return TEXT("LevelThemeAssetEditor_Layout_v1"); }
};
