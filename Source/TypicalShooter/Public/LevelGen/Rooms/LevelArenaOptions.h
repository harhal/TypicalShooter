// What the plan may build an arena as: a big arena's style by its height (BiomeSettings R10a), the boss arena's core
// (ArenaCores R2), picked by weight before the arena is placed. Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomHeight.h"
#include "LevelGen/Tiles/LevelTileCell.h"
#include "LevelArenaOptions.generated.h"

/** A core of a style's tile set: the shape the arena would have. */
USTRUCT()
struct TYPICALSHOOTER_API FLevelArenaCoreOption
{
	GENERATED_BODY()

	/** Its entry in the Core role of the style's tile set. */
	UPROPERTY()
	int32 Entry = INDEX_NONE;

	UPROPERTY()
	float Weight = 0.f;

	UPROPERTY()
	TArray<FLevelTileCell> Cells;
};

/** A big arena style: one per entry of the biome's list, in its order. */
USTRUCT()
struct TYPICALSHOOTER_API FLevelArenaStyleOption
{
	GENERATED_BODY()

	UPROPERTY()
	ELevelRoomHeight Height = ELevelRoomHeight::OneLayer;

	UPROPERTY()
	float Weight = 1.f;
};

namespace LevelArenaOptions
{
	/** An index of Styles by weight; INDEX_NONE if none has a weight. */
	TYPICALSHOOTER_API int32 PickStyle(const TArray<FLevelArenaStyleOption>& Styles, FRandomStream& Random);

	/** The indices of Cores in the order to try them: each next one by weight among the rest (ArenaCores R3). A
	 *  core without a weight or cells is left out. */
	TYPICALSHOOTER_API TArray<int32> OrderCores(const TArray<FLevelArenaCoreOption>& Cores, FRandomStream& Random);
}
