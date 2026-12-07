// Parameters of a level (LevelGeneration R4): what an exit promises for the next level.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelShapeParams.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelParams.generated.h"

class ULevelBiome;
class ULootTable;

/** What a client needs to build the level's static geometry itself (R14): replicated by the builder. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelBuildInfo
{
	GENERATED_BODY()

	/** Grows with every build on the server; 0 = nothing built yet. */
	UPROPERTY(BlueprintReadOnly, Category = "Level")
	int32 BuildNumber = 0;

	/** Seed the layout was generated with (after retries): generating with it succeeds at once. */
	UPROPERTY(BlueprintReadOnly, Category = "Level")
	int32 Seed = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Level")
	TObjectPtr<const ULevelBiome> Biome;

	UPROPERTY(BlueprintReadOnly, Category = "Level")
	FLevelShapeParams Shape;

	/** Layered levels (ALevelRoomsBuilder). */
	UPROPERTY(BlueprintReadOnly, Category = "Level")
	FLevelRoomsParams Rooms;
};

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

	/** Layered levels (ALevelRoomsBuilder). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	FLevelRoomsParams Rooms;
};
