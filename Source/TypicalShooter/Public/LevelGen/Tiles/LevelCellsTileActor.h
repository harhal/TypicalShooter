// A tile laid over several cells by a rigid template of cells with roles (CoreEditor R1, R5; TileActor R12): room cores and
// multi-tile structures share it, and the cell editor works on it. The cells are data of the class: read them from its
// default object.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTileCell.h"
#include "LevelCellsTileActor.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API ALevelCellsTileActor : public ALevelTileActor
{
	GENERATED_BODY()

public:
	/** Cells the tile covers with their roles, offsets from its anchor cell (the actor's origin), one layer; empty = the
	 *  anchor alone, Solid. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cells", meta = (TitleProperty = "{Role} {Offset}"))
	TArray<FLevelTileCell> Cells;

	/** Every cell's level cell, rotated by Steps (LevelTileCells::Place). */
	TArray<FLevelCell> GetCells(const FLevelCell& Anchor, int32 Steps) const;

	/** The cells with their roles, rotated by Steps. */
	TArray<FLevelPlacedTileCell> GetPlacedCells(const FLevelCell& Anchor, int32 Steps) const;
};
