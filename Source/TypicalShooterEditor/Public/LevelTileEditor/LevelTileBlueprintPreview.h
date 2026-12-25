// A tile in the viewport of its blueprint's window (TileActor R7, R8): the lines of LevelTilePreviewLines around the preview
// actor, a structure's parts on their cells and the tile's issues. Owned by the window's tabs, one per window.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "EditorUndoClient.h"
#include "LevelGen/Tiles/LevelTilePreviewLines.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

class FBlueprintEditor;
class UBlueprint;

class TYPICALSHOOTEREDITOR_API FLevelTileBlueprintPreview : public TSharedFromThis<FLevelTileBlueprintPreview>, public FSelfRegisteringEditorUndoClient
{
public:
	/** Of the window that edits a tile's blueprint. */
	static TSharedRef<FLevelTileBlueprintPreview> Create(const TSharedRef<FBlueprintEditor>& Editor);
	virtual ~FLevelTileBlueprintPreview() override;

	UBlueprint* GetBlueprint() const { return Blueprint.Get(); }
	/** The tile's data as last compiled and edited: the default object of the blueprint's class. */
	ALevelTileActor* GetTile() const;

	const FLevelTilePreviewView& GetView() const { return View; }
	/** Shows the tile in another place; numbers are kept in their range. */
	void SetView(const FLevelTilePreviewView& InView);

	/** Checks and draws the tile again; the window does it by itself a tick after a change. */
	void Refresh();
	/** The tile changed since the last Refresh. */
	bool IsStale() const { return Pending.IsValid(); }
	FSimpleMulticastDelegate& OnRefreshed() { return Refreshed; }

	const TArray<FLevelTileIssue>& GetIssues() const { return Issues; }
	const ULineBatchComponent* GetLines() const { return Lines.Get(); }
	TArray<AActor*> GetPartActors() const;

	// FEditorUndoClient
	virtual void PostUndo(bool bSuccess) override { MarkStale(); }
	virtual void PostRedo(bool bSuccess) override { MarkStale(); }

private:
	explicit FLevelTileBlueprintPreview(const TSharedRef<FBlueprintEditor>& InEditor);

	void MarkStale();
	void HandleTileConstructed(const ALevelTileActor& Actor);
	void HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& Event);
	void RebuildParts(const FLevelRoomGeometry& Geometry, const FTransform& CellFrame);

	TWeakPtr<FBlueprintEditor> Editor;
	TWeakObjectPtr<UBlueprint> Blueprint;
	TWeakObjectPtr<ULineBatchComponent> Lines;
	TArray<TWeakObjectPtr<AActor>> Parts;
	FLevelTilePreviewView View;
	TArray<FLevelTileIssue> Issues;
	FSimpleMulticastDelegate Refreshed;
	FTSTicker::FDelegateHandle Pending;
};
