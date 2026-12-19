// A room core: an optional multi-cell tile (its cells: ULevelCellsTile) a room is built around (LevelGenerationRules B1). A room style's tile set lists
// its cores in the Core role with their weights (BiomeSettings): the style decides which rooms they stand in.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelCellsTile.h"
#include "LevelCoreTile.generated.h"

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelCoreTile : public ULevelCellsTile
{
	GENERATED_BODY()

public:
	ULevelCoreTile();

	/** May cover cells with doors (it keeps their way in free, e.g. a pedestal in the middle). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	bool bAllowsDoorCells = false;
};
