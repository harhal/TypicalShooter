// How high a room stands (BiomeSettings R10a): set by its style, applied by the level plan to the big arenas.

#pragma once

#include "CoreMinimal.h"
#include "LevelRoomHeight.generated.h"

UENUM(BlueprintType)
enum class ELevelRoomHeight : uint8
{
	OneLayer,
	/** Air over the floor: walls two layers high, corridors above may look down or bridge it (LevelStructures R11). */
	Tall,
	/** A terrace over part of the floor on the next layer, a ramp up to it (LevelGenerationRules A5). */
	TwoLayer,
};

/** A height the plan may give a big arena, by the weight of the biome's style entry it stands for. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelRoomHeightOption
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Height")
	ELevelRoomHeight Height = ELevelRoomHeight::OneLayer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Height", meta = (ClampMin = 0))
	float Weight = 1.f;
};
