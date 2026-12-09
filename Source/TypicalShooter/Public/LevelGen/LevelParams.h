// Parameters of a level (LevelGeneration R4): what an exit promises for the next level.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelShapeParams.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelParams.generated.h"

class ULevelBiome;
class ULootTable;
class UTexture2D;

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

	/** Number of the level in the run (1-based); 0 = the builder has no run. */
	UPROPERTY(BlueprintReadOnly, Category = "Level")
	int32 RunLevelNumber = 0;

	/** Loot and enemy level (Run R7, R8). */
	UPROPERTY(BlueprintReadOnly, Category = "Level")
	int32 Level = 1;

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

	/** Loot and enemy level (Run R7, R8). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 1, ClampMax = 100))
	int32 Level = 1;

	/** Number of this level in the run (1-based) and the run's length, for the exit sign; 0 = not in a run (Run R4). */
	UPROPERTY(BlueprintReadOnly, Category = "Level")
	int32 RunLevelNumber = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Level")
	int32 RunLevelCount = 0;

	/** The exit leaves the run's last level: using it completes the run (Run R5). */
	UPROPERTY(BlueprintReadOnly, Category = "Level")
	bool bEndsRun = false;

	/** Loot of the reward containers (overrides the biome's table there); none = the biome's loot only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	TObjectPtr<const ULootTable> RewardTable;

	/** Shown on the exit leading here (interaction list, sign). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	FText RewardName;

	/** Reward icon on the exit hologram (R16); none = no hologram. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	TObjectPtr<UTexture2D> RewardIcon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	FLevelShapeParams Shape;

	/** Layered levels (ALevelRoomsBuilder). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	FLevelRoomsParams Rooms;
};
