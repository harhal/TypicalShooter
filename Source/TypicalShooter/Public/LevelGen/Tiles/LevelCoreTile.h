// A room core: an optional multi-cell tile a room is built around (LevelGenerationRules B1). A room style's tile set lists
// its cores in the Core role with their weights (BiomeSettings): the style decides which rooms they stand in.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileCell.h"
#include "LevelCoreTile.generated.h"

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelCoreTile : public ULevelTile
{
	GENERATED_BODY()

public:
	ULevelCoreTile();

	/** Cells the core covers with their roles (CoreEditor R1), offsets from its anchor cell (the prefab's origin), one
	 *  layer; empty = the anchor alone, Solid. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core", meta = (TitleProperty = "{Role} {Offset}"))
	TArray<FLevelTileCell> Cells;

	/** May cover cells with doors (it keeps their way in free, e.g. a pedestal in the middle). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	bool bAllowsDoorCells = false;

	/** Every cell's level cell, rotated by Steps (LevelTileCells::Place). */
	TArray<FLevelCell> GetCells(const FLevelCell& Anchor, int32 Steps) const;

	/** The cells with their roles, rotated by Steps. */
	TArray<FLevelPlacedTileCell> GetPlacedCells(const FLevelCell& Anchor, int32 Steps) const;
};
