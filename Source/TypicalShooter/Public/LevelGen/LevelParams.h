// Parameters of a level (LevelGeneration R4): what an exit promises for the next level.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelShapeParams.h"
#include "LevelParams.generated.h"

class ULevelBiome;
class ULootTable;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	TObjectPtr<const ULevelBiome> Biome;

	/** Loot of the reward containers (overrides the biome's table there); none = the biome's loot only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	TObjectPtr<const ULootTable> RewardTable;

	/** Shown on the exit leading here (interaction list, sign). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	FText RewardName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	FLevelShapeParams Shape;
};
