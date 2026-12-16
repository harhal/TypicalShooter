// A room core: an optional multi-cell tile a room is built around (LevelGenerationRules B1). A room style's tile set lists
// its cores in the Core role with their weights (BiomeSettings): the style decides which rooms they stand in.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelCoreTile.generated.h"

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelCoreTile : public ULevelTile
{
	GENERATED_BODY()

public:
	ULevelCoreTile();

	/** Cells the core covers, axial offsets from its anchor cell (the prefab's origin), one layer; empty = the anchor alone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	TArray<FHhAxialCoord> Footprint;

	/** May cover cells with doors (it keeps their way in free, e.g. a pedestal in the middle). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	bool bAllowsDoorCells = false;

	/** Footprint cells rotated by Steps (LevelCoreFootprint::GetCells). */
	TArray<FLevelCell> GetCells(const FLevelCell& Anchor, int32 Steps) const;
};
