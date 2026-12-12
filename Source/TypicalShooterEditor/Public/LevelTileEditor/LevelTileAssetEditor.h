// The asset editor of a level tile (LevelTiles R11): the tile on its hex cell, its details and issues.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelTileEditor/LevelTileEditorToolkit.h"

class ULevelTile;

class TYPICALSHOOTEREDITOR_API FLevelTileAssetEditor : public FLevelTileEditorToolkit
{
public:
	static const FName ToolkitName;

	ULevelTile* GetTile() const;

	/** Context of the preview: the kind of the room the piece stands in and a chamfer's height in layers. */
	ELevelRoomKind RoomKind = ELevelRoomKind::Corridor;
	int32 Layers = 1;

	virtual FName GetToolkitFName() const override { return ToolkitName; }
	virtual FText GetBaseToolkitName() const override;

protected:
	virtual void ShowAsset(FLevelTileEditorScene& InScene) override;
	virtual FName GetLayoutName() const override { return TEXT("LevelTileAssetEditor_Layout_v1"); }
};
