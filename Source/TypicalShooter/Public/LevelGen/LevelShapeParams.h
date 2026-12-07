// Size and shape of a generated level (LevelGeneration R4, R6); grows with the generator steps.

#pragma once

#include "CoreMinimal.h"
#include "LevelShapeParams.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelShapeParams
{
	GENERATED_BODY()

	/** Tiles form a hex of this radius around the origin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 1))
	int32 Radius = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 1, ClampMax = 6))
	int32 ExitCount = 3;

	/** Minimal hex distance between the entrance and an exit and between two exits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 1))
	int32 MinExitDistance = 5;

	/** Maze shape: 0 = long winding corridors, 1 = many short branches and dead ends. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 0, ClampMax = 1))
	float BranchChance = 0.5f;

	/** Share of the closed neighbour pairs left after the maze that become passages (loops). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 0, ClampMax = 1))
	float LoopRatio = 0.1f;

	/** Highest tile level; levels are 0..MaxHeight height steps. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 0))
	int32 MaxHeight = 2;

	/** Chance that a tile is one step above or below the tile it was reached from. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 0, ClampMax = 1))
	float HeightChangeChance = 0.3f;

	/** Tiles enemies spawn on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 0))
	int32 SpawnCount = 4;

	/** Minimal number of steps along passages from the entrance to a spawn tile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 0))
	int32 MinSpawnDistance = 4;

	/** Item containers, placed off the main path (dead ends first). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 0))
	int32 ContainerCount = 3;
};
