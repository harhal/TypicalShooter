// Boss arena style (BossArena R6): an arena style of its own per biome with its size. Its fight is the boss of the
// run's level (FRunLevel::BossClass), so it needs no encounter; it has no puzzles either.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelBossArenaStyle.generated.h"

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelBossArenaStyle : public ULevelArenaStyle
{
	GENERATED_BODY()

public:
	/** Cells of the arena's floor, required; it always has a radius 1 hex core (7 cells). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	FLevelSizeRange Size = {0, 0};
};
