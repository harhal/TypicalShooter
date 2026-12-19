// The preview scene of the level tile asset editors (LevelTiles R10): a tile on its hex cell (ALevelTilePreview) or a
// style on the mini layout (ALevelStylePreview) in a world of its own, plus the issues of what is shown.

#pragma once

#include "CoreMinimal.h"
#include "PreviewScene.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

class ALevelStylePreview;
class ALevelTilePreview;
class ULevelBiome;
class ULevelTile;
class ULevelTileSet;
class ULevelTheme;

class TYPICALSHOOTEREDITOR_API FLevelTileEditorScene : public FPreviewScene
{
public:
	FLevelTileEditorScene();

	/**
	 * Shows Tile where the builder puts it in a room of RoomKind (Layers: chamfer height; CoreRotation: a core's turn);
	 * Set feeds "Next Variant".
	 */
	void ShowTile(const ULevelTile* Tile, const ULevelTileSet* Set, ELevelRoomKind RoomKind, int32 Layers, int32 CoreRotation = 0);

	/** Builds the mini layout from Set in Style; Biome supplies what the set lacks (may be null). */
	void ShowTheme(const ULevelTheme* Theme, const ULevelTileSet* Set, const ULevelBiome* Biome);

	/** Issues of what is shown: the tile's (measured in this world) or the style's. */
	const TArray<FLevelTileIssue>& GetIssues() const { return Issues; }

	/** What the camera should frame. */
	FBox GetBounds() const;

	ALevelTilePreview* GetTilePreview() const { return TilePreview; }
	ALevelStylePreview* GetStylePreview() const { return StylePreview; }

	virtual void AddReferencedObjects(FReferenceCollector& Collector) override;
	virtual FString GetReferencerName() const override { return TEXT("FLevelTileEditorScene"); }

private:
	void ClearTile();
	void ClearStyle();

	TObjectPtr<ALevelTilePreview> TilePreview;
	TObjectPtr<ALevelStylePreview> StylePreview;
	TArray<FLevelTileIssue> Issues;
};
