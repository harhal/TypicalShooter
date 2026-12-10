// A biome's level tiles to pick pieces from (LevelTiles R2).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelTileSet.generated.h"

class ULevelTile;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelTileSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiles")
	TArray<TObjectPtr<const ULevelTile>> Tiles;

#if WITH_EDITOR
	/** LevelTileValidation::CheckSet (LevelTiles R6); the tiles validate themselves. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
