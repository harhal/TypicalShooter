// Reward rarity along the way (LevelGenerationRules B10): base of the reward's block + the steps on the easiest way from
// the entrance to it (puzzles, mechanisms, walls to shoot through) + its own puzzle. Pure: the builder runs it after the
// puzzles are fitted to the slots.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;
enum class EPowerSourceRefill : uint8;

/** Resource below = what the mechanisms whose spot does not say it (FLevelMechanismSpot::Resource) take. */
namespace LevelRewardRarity
{
	/** Step of a mechanism taking Resource (soul / battery; others 0). */
	TYPICALSHOOTER_API int32 GetMechanismStep(const FLevelRoomsParams& Params, EPowerSourceRefill Resource);

	/**
	 * Step of passing a door: a mechanism door by Resource, a reward room's wall by its puzzle (a wall to shoot through
	 * when the puzzle has no triggers), 0 for the rest.
	 */
	TYPICALSHOOTER_API int32 GetDoorStep(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, int32 Door, EPowerSourceRefill Resource);

	/** Fewest steps from the entrance to every block it reaches (broken doors do not connect). */
	TYPICALSHOOTER_API TMap<int32, int32> FindEasiestSteps(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, EPowerSourceRefill Resource);

	/** Rarity of Layout.Rewards[Reward] given the easiest steps. */
	TYPICALSHOOTER_API int32 GetQuality(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, int32 Reward,
		const TMap<int32, int32>& Steps, EPowerSourceRefill Resource);

	/** Rewrites the rewards' and bonus elevators' Quality. */
	TYPICALSHOOTER_API void Apply(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, EPowerSourceRefill Resource);
}
