// "Create Prefab" of the tile editor (LevelTiles R11): a new Blueprint for a tile, next to it.

#pragma once

#include "CoreMinimal.h"

class UBlueprint;
class ULevelTile;
class ULevelTileSet;

namespace LevelTilePrefabs
{
	/** Parent of a new prefab: the tile's prefab, else the prefab of Template's general tile of its role (no filters). */
	TYPICALSHOOTEREDITOR_API UClass* GetParentClass(const ULevelTile& Tile, const ULevelTileSet* Template);

	/**
	 * Creates BP_<tile name without "DA_"> (made unique) in the tile's folder, a child of GetParentClass, and makes it the
	 * tile's prefab (undoable). Null without a parent.
	 */
	TYPICALSHOOTEREDITOR_API UBlueprint* CreatePrefab(ULevelTile& Tile, const ULevelTileSet* Template);

	/** The template set of Project Settings -> Game -> Level Generation (loaded). */
	TYPICALSHOOTEREDITOR_API const ULevelTileSet* GetTemplateSet();
}
