// Reading the reward and spawn points of a tile prefab from its class, without spawning it (LevelGenerationRules B4).

#pragma once

#include "CoreMinimal.h"

/** A prefab's points, in its frame. */
struct TYPICALSHOOTER_API FLevelTilePoints
{
	TArray<FTransform> Rewards;
	TArray<FTransform> Spawns;

	bool IsEmpty() const { return Rewards.IsEmpty() && Spawns.IsEmpty(); }
};

namespace LevelTilePoints
{
	TYPICALSHOOTER_API FLevelTilePoints Collect(const UClass* Prefab);
}
