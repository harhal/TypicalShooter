// Boss arena style (BossArena R6): an arena style of its own per biome. The arena has the shape of a core of its tile set
// (ArenaCores R1), in one layer or tall. Its fight is the boss of the run's level (FRunLevel::BossClass), so it needs no
// encounter; it has no puzzles either.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelBossArenaStyle.generated.h"

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelBossArenaStyle : public ULevelArenaStyle
{
	GENERATED_BODY()
};
