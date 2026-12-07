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
};
