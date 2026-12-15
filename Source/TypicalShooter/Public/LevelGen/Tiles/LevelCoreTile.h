// A room core: an optional multi-cell tile a room is built around (LevelGenerationRules B1); a room style names its core
// (BiomeSettings R7).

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

	/** Core selection is independent of tile-set selection; these constraints belong to the core asset. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core", meta = (ClampMin = 0))
	float Weight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	TArray<ELevelRoomKind> RoomKinds;

	/** Cells the core covers, axial offsets from its anchor cell (the prefab's origin), one layer; empty = the anchor alone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	TArray<FHhAxialCoord> Footprint;

	/** May cover cells with doors (it keeps their way in free, e.g. a pedestal in the middle). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	bool bAllowsDoorCells = false;

	/** Footprint cells rotated by Steps (LevelCoreFootprint::GetCells). */
	TArray<FLevelCell> GetCells(const FLevelCell& Anchor, int32 Steps) const;
};
