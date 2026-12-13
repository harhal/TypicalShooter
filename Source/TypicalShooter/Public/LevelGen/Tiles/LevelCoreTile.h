// A room core: an optional multi-cell tile a room's role picks, which picks the room's style (LevelGenerationRules B1).

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelCoreTile.generated.h"

class ULevelArenaStyle;

/** A style a core may give its room, with its chance. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelCoreStyle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	TObjectPtr<const ULevelArenaStyle> Style;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core", meta = (ClampMin = 0))
	float Weight = 1.f;
};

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

	/** Styles the room takes from the core; empty = the biome's lists. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	TArray<FLevelCoreStyle> Styles;

	/** Footprint cells rotated by Steps (LevelCoreFootprint::GetCells). */
	TArray<FLevelCell> GetCells(const FLevelCell& Anchor, int32 Steps) const;
};
