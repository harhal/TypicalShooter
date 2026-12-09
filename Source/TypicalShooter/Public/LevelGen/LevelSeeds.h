// Seeds derived from a level seed: the next level through an exit, the loot of the level's containers.

#pragma once

#include "CoreMinimal.h"

namespace LevelSeeds
{
	/** Seed of a level reached through an exit: Hash(run seed, level number, exit index), never 0. */
	TYPICALSHOOTER_API int32 MakeLevelSeed(int32 RunSeed, int32 LevelNumber, int32 ExitIndex);

	/** Loot seed of the level's Index-th reward container, never 0. */
	TYPICALSHOOTER_API int32 MakeContainerSeed(int32 LevelSeed, int32 Index);
}
