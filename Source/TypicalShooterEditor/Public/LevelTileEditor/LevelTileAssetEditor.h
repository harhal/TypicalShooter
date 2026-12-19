// The asset editor of a level tile (LevelTiles R11): the tile on its hex cell, its details and issues.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelTileEditor/LevelTileEditorToolkit.h"

class ULevelCellsTile;
class ULevelTile;
class SLevelCoreCellsPanel;

class TYPICALSHOOTEREDITOR_API FLevelTileAssetEditor : public FLevelTileEditorToolkit
{
public:
	static const FName ToolkitName;
	/** The "Cells" tab, only for multi-cell tiles (cores, structures; CoreEditor R4). */
	static const FName CellsTabId;

	ULevelTile* GetTile() const;
	/** The asset if it is a multi-cell tile (ULevelCellsTile). */
	ULevelCellsTile* GetCellsTile() const;
	/** The cell grid of a multi-cell tile; null for other tiles. */
	TSharedPtr<SLevelCoreCellsPanel> GetCellsPanel() const { return CellsPanel; }

	/** Context of the preview: the kind of the room the piece stands in and a chamfer's height in layers. */
	ELevelRoomKind RoomKind = ELevelRoomKind::Corridor;
	int32 Layers = 1;

	/** A core's turn in 60 degree steps (0-5), as the builder may turn it. */
	int32 CoreRotation = 0;

	/** Turns a core's preview (prefab and cells). */
	void SetCoreRotation(int32 Steps);

	/** Sets the preview context and shows the tile in it. */
	void SetContext(ELevelRoomKind InRoomKind, int32 InLayers);

	virtual FName GetToolkitFName() const override { return ToolkitName; }
	virtual FText GetBaseToolkitName() const override;
	virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;

protected:
	virtual void ShowAsset(FLevelTileEditorScene& InScene) override;
	virtual FName GetLayoutName() const override;
	virtual TSharedRef<FTabManager::FLayout> MakeLayout() const override;
	virtual void ExtendToolbar(FToolBarBuilder& Builder) override;

private:
	TSharedRef<SWidget> MakeRoomKindMenu();
	void CreatePrefab();
	bool CanCreatePrefab() const;

	TSharedPtr<SLevelCoreCellsPanel> CellsPanel;
};
