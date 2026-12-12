// The asset editor of a level tile style (LevelTiles R13): the mini layout of the template set in the style, its issues.

#pragma once

#include "CoreMinimal.h"
#include "LevelTileEditor/LevelTileEditorToolkit.h"

class ULevelTileStyle;

class TYPICALSHOOTEREDITOR_API FLevelTileStyleAssetEditor : public FLevelTileEditorToolkit
{
public:
	static const FName ToolkitName;

	ULevelTileStyle* GetStyle() const;

	virtual FName GetToolkitFName() const override { return ToolkitName; }
	virtual FText GetBaseToolkitName() const override;

protected:
	virtual void ShowAsset(FLevelTileEditorScene& InScene) override;
	virtual FName GetLayoutName() const override { return TEXT("LevelTileStyleAssetEditor_Layout_v1"); }
};
