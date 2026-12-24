// The asset editor of a level theme (LevelTiles R13, BiomeSettings R4): the mini layout of the template set in the theme, its issues.

#pragma once

#include "CoreMinimal.h"
#include "LevelTileEditor/LevelTileEditorToolkit.h"

class ULevelTheme;

class TYPICALSHOOTEREDITOR_API FLevelThemeAssetEditor : public FLevelTileEditorToolkit
{
public:
	ULevelTheme* GetTheme() const;

protected:
	virtual void ShowAsset(FLevelTileEditorScene& InScene) override;
	virtual ELevelTileEditorWindow GetWindow() const override { return ELevelTileEditorWindow::Theme; }
};
