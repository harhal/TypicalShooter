// Reward rarity along the way (LevelGenerationRules B10, TileStates R14): base of the reward's block + the efforts on the
// easiest way from the entrance to it (what powers the doors, walls to shoot through) + its own source's. Pure: the builder
// runs it after the puzzles are fitted to the slots and the efforts are read from the picked prefabs.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRewardRarity
{
	/**
	 * Effort of passing a door: its mechanism's (0 with the element inside; with its puzzle if it needs power), its puzzle's,
	 * a reward room's wall without either is shot through; 0 for the rest.
	 */
	TYPICALSHOOTER_API int32 GetDoorEffort(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, int32 Door);

	/** Least effort from the entrance to every block it reaches (broken doors do not connect). */
	TYPICALSHOOTER_API TMap<int32, int32> FindEasiestEfforts(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params);

	/** Rarity of Layout.Rewards[Reward] given the least efforts. */
	TYPICALSHOOTER_API int32 GetQuality(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, int32 Reward, const TMap<int32, int32>& Efforts);

	/** Rewrites the rewards' and bonus elevators' Quality. */
	TYPICALSHOOTER_API void Apply(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params);
}
