// The asset editor of a level tile set (LevelTiles R12): its tiles by role, the chosen one in the viewport, the set's
// and the chosen tile's issues.

#pragma once

#include "CoreMinimal.h"
#include "LevelTileEditor/LevelTileEditorToolkit.h"
#include "Templates/SubclassOf.h"

class SLevelTileSetList;
class ALevelTileActor;
class ULevelTileSet;

class TYPICALSHOOTEREDITOR_API FLevelTileSetAssetEditor : public FLevelTileEditorToolkit
{
public:
	ULevelTileSet* GetSet() const;
	/** The set's tiles by role (stable), without empty entries; loads their classes. */
	TArray<TSubclassOf<ALevelTileActor>> GetListedTiles() const;
	TSubclassOf<ALevelTileActor> GetSelectedTile() const;

	/** Shows a tile (one of the set's). */
	void SelectTile(const TSubclassOf<ALevelTileActor>& TileClass);
	/** Shows the next tile of the chosen one's role. */
	void NextVariant();

	virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;

protected:
	virtual void ShowAsset(FLevelTileEditorScene& InScene) override;
	virtual bool IsShownObject(const UObject* Object) const override;
	virtual void GatherIssues(const FLevelTileEditorScene& InScene, TArray<FLevelTileIssue>& Out) const override;
	virtual TSharedRef<FTabManager::FLayout> MakeLayout() const override;
	virtual ELevelTileEditorWindow GetWindow() const override { return ELevelTileEditorWindow::Set; }
	virtual void ExtendToolbar(FToolBarBuilder& Builder) override;

private:
	TSharedPtr<SLevelTileSetList> List;
	TWeakObjectPtr<UClass> Selected;
};
