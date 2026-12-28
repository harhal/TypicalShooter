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

public:
	/** What the boss of this arena needs from every core (BossCentaur R29), 0 - nothing. Pillars: Cover cells to hide behind and
	 *  to break a ram on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (ClampMin = "0"))
	int32 MinPillars = 0;

	/** Straight rows of at least this many passable cells, to gallop along... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (ClampMin = "0"))
	int32 MinRunCells = 0;

	/** ... in this many of the three directions of the grid. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (ClampMin = "0", ClampMax = "3"))
	int32 MinRunDirections = 0;
};
