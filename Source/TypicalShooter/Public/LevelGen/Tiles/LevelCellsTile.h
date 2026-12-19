// A tile laid over several cells by a rigid template of cells with roles (CoreEditor R1, R5): room cores and multi-tile
// structures share it, and the cell editor works on it.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileCell.h"
#include "LevelCellsTile.generated.h"

UCLASS(Abstract, BlueprintType)
class TYPICALSHOOTER_API ULevelCellsTile : public ULevelTile
{
	GENERATED_BODY()

public:
	/** Cells the tile covers with their roles, offsets from its anchor cell (the prefab's origin), one layer; empty = the
	 *  anchor alone, Solid. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cells", meta = (TitleProperty = "{Role} {Offset}"))
	TArray<FLevelTileCell> Cells;

	/** Every cell's level cell, rotated by Steps (LevelTileCells::Place). */
	TArray<FLevelCell> GetCells(const FLevelCell& Anchor, int32 Steps) const;

	/** The cells with their roles, rotated by Steps. */
	TArray<FLevelPlacedTileCell> GetPlacedCells(const FLevelCell& Anchor, int32 Steps) const;
};
