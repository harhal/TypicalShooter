// The asset editor of a level tile set (LevelTiles R12): its tiles by role, the chosen one in the viewport, the set's
// and the chosen tile's issues.

#pragma once

#include "CoreMinimal.h"
#include "LevelTileEditor/LevelTileEditorToolkit.h"

class SLevelTileSetList;
class ULevelTile;
class ULevelTileSet;

class TYPICALSHOOTEREDITOR_API FLevelTileSetAssetEditor : public FLevelTileEditorToolkit
{
public:
	static const FName ToolkitName;
	static const FName TilesTabId;

	ULevelTileSet* GetSet() const;
	/** The set's tiles by role (stable), without empty entries. */
	TArray<const ULevelTile*> GetListedTiles() const;
	const ULevelTile* GetSelectedTile() const { return Selected.Get(); }

	/** Shows Tile (one of the set's). */
	void SelectTile(const ULevelTile* Tile);
	/** Shows the next tile of the chosen one's role. */
	void NextVariant();

	virtual FName GetToolkitFName() const override { return ToolkitName; }
	virtual FText GetBaseToolkitName() const override;
	virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;

protected:
	virtual void ShowAsset(FLevelTileEditorScene& InScene) override;
	virtual bool IsShownObject(const UObject* Object) const override;
	virtual void GatherIssues(const FLevelTileEditorScene& InScene, TArray<FLevelTileIssue>& Out) const override;
	virtual TSharedRef<FTabManager::FLayout> MakeLayout() const override;
	virtual FName GetLayoutName() const override { return TEXT("LevelTileSetAssetEditor_Layout_v1"); }
	virtual void ExtendToolbar(FToolBarBuilder& Builder) override;

private:
	TSharedPtr<SLevelTileSetList> List;
	TWeakObjectPtr<const ULevelTile> Selected;
};
