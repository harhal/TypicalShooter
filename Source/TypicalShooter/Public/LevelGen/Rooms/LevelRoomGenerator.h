// The whole layered level generator: plan, arena rewards, doors, with retries on the next seeds (LevelRooms R18).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * Generates a layout: BuildPlan, PlaceArenaRewards, AssignDoors, PlaceArenaPuzzleTriggers, all from FRandomStream(seed).
	 * Attempt K uses seed Seed + K; a plan that does not fit moves to the next attempt. OutLayout.Seed = the seed that worked. After
	 * MaxAttempts failures logs an error and returns false. OutAttempts (optional) = attempts made.
	 */
	TYPICALSHOOTER_API bool Generate(const FLevelRoomsParams& Params, int32 Seed, int32 MaxAttempts, FLevelRoomLayout& OutLayout,
		int32* OutAttempts = nullptr);
}
