// A room core: an optional multi-cell tile a room is built around (LevelGenerationRules B1, TileActor R12). A room style's
// tile set lists its cores in the Core role with their weights: the style decides which rooms they stand in.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelCellsTileActor.h"
#include "LevelCoreTileActor.generated.h"

UCLASS()
class TYPICALSHOOTER_API ALevelCoreTileActor : public ALevelCellsTileActor
{
	GENERATED_BODY()

public:
	ALevelCoreTileActor();

	/** May cover cells with doors (it keeps their way in free, e.g. a pedestal in the middle). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Core")
	bool bAllowsDoorCells = false;
};
