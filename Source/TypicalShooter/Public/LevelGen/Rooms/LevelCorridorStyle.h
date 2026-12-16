// Corridor style (BiomeSettings R6): the corridors, the stairs between their layers (its set's Elevator tiles).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelCorridorStyle.generated.h"

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelCorridorStyle : public ULevelRoomStyle
{
	GENERATED_BODY()

public:
	/** Chance that a corridor goes on straight at each next cell; else it turns at random (BiomeSettings R14). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridors", meta = (ClampMin = 0, ClampMax = 1))
	float StraightChance = 0.6f;
};
