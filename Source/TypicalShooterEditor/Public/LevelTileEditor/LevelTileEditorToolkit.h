// Common part of the level tile asset editors (LevelTiles R10): a viewport on its own preview scene, the asset's details
// and the issue list; an edit of the asset (details, undo / redo) rebuilds the scene and the issues.

#pragma once

#include "CoreMinimal.h"
#include "EditorUndoClient.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

class FLevelTileEditorScene;
class IDetailsView;
class SLevelTileEditorViewport;
class SLevelTileIssueList;
struct FLevelTileIssue;

class TYPICALSHOOTEREDITOR_API FLevelTileEditorToolkit : public FAssetEditorToolkit, public FSelfRegisteringEditorUndoClient
{
public:
	static const FName ViewportTabId;
	static const FName DetailsTabId;
	static const FName IssuesTabId;

	FLevelTileEditorToolkit();
	virtual ~FLevelTileEditorToolkit() override;

	/** Opens the window for Asset (standalone or inside a level editor). */
	void InitEditor(const EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host, UObject* InAsset);

	FLevelTileEditorScene& GetScene() const { return *Scene; }
	/** Issues of the asset as the last rebuild found them. */
	const TArray<FLevelTileIssue>& GetIssues() const { return Issues; }
	TSharedPtr<SLevelTileEditorViewport> GetViewport() const { return Viewport; }
	/** Rows in the issue list. */
	int32 GetShownIssueCount() const;

	/** Shows the asset again: rebuilds the scene and the issue list. */
	void Refresh();

	// FAssetEditorToolkit
	virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	virtual FString GetWorldCentricTabPrefix() const override { return GetBaseToolkitName().ToString(); }
	virtual FLinearColor GetWorldCentricTabColorScale() const override { return FLinearColor(0.f, 0.8f, 0.9f, 0.5f); }

	// FEditorUndoClient
	virtual void PostUndo(bool bSuccess) override { Refresh(); }
	virtual void PostRedo(bool bSuccess) override { Refresh(); }

protected:
	/** Puts the asset into the scene (ShowTile / ShowStyle). */
	virtual void ShowAsset(FLevelTileEditorScene& InScene) = 0;
	/** An edit of Object should rebuild the window (default: the asset itself). */
	virtual bool IsShownObject(const UObject* Object) const { return Object == Asset; }
	/** Issues to list after a rebuild (default: the scene's). */
	virtual void GatherIssues(const FLevelTileEditorScene& InScene, TArray<FLevelTileIssue>& Out) const;
	/** Tabs of the window (default: viewport | details over issues). */
	virtual TSharedRef<FTabManager::FLayout> MakeLayout() const;
	/** Adds the editor's own controls after the asset buttons of the toolbar. */
	virtual void ExtendToolbar(class FToolBarBuilder& Builder) {}
	/** Name of the layout saved in the editor's ini; change it when the tabs change. */
	virtual FName GetLayoutName() const = 0;

	UObject* GetAsset() const { return Asset; }

private:
	void HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& Event);

	TObjectPtr<UObject> Asset;
	TSharedPtr<FLevelTileEditorScene> Scene;
	TSharedPtr<SLevelTileEditorViewport> Viewport;
	TSharedPtr<IDetailsView> Details;
	TSharedPtr<SLevelTileIssueList> IssueList;
	TArray<FLevelTileIssue> Issues;
	bool bFramed = false;
};
