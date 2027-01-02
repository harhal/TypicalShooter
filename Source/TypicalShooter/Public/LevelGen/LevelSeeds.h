// Seeds derived from a level seed: the next level through an exit, the loot of the level's containers, the salted
// streams of the generation's parts.

#pragma once

#include "CoreMinimal.h"
#include "LevelSeeds.generated.h"

/** The parts of the game that roll on their own. The name is part of the seed: renaming one changes its rolls in every level. */
UENUM()
enum class ELevelSeedStream : uint8
{
	LevelContainer,
	LevelRewardContainer,
	LevelRoomArenaStyles,
	LevelRoomArenaWaves,
	LevelRoomArenas,
	LevelRoomBlockArenaWaves,
	LevelRoomBlockArenas,
	LevelRoomBossReward,
	LevelRoomCores,
	LevelRoomCover,
	LevelRoomExits,
	LevelRoomGrates,
	LevelRoomPointTiles,
	LevelRoomPuzzleSlots,
	LevelRoomRewardTiles,
	LevelRoomShop,
	LevelRoomSlotObjects,
	LevelRoomStations,
	LevelRoomStructures,
	LevelRoomTwoLayer,
	LevelShop,
	NextRun,
	RunExits,
	RunFirstBiome,
};

namespace LevelSeeds
{
	/** Seed of a level reached through an exit: Hash(run seed, level number, exit index), never 0. */
	TYPICALSHOOTER_API int32 MakeLevelSeed(int32 RunSeed, int32 LevelNumber, int32 ExitIndex);

	/** Loot seed of the level's Index-th reward container, never 0. */
	TYPICALSHOOTER_API int32 MakeContainerSeed(int32 LevelSeed, int32 Index);

	/** Hash(Seed, name of Stream): a seed of its own for one part of the generation, so other parts do not shift it. */
	TYPICALSHOOTER_API uint32 Salt(int32 Seed, ELevelSeedStream Stream);

	/** A random stream seeded with Salt(Seed, Stream). */
	TYPICALSHOOTER_API FRandomStream MakeStream(int32 Seed, ELevelSeedStream Stream);
}
