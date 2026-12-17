// The whole layered level generator: plan, working level, its complications, with retries on the next seeds (LevelRooms R18).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/** After BuildPlan (TileStates R25, R26): rewards, loops and bypasses, everything working, and the main route. */
	TYPICALSHOOTER_API void BuildWorkingLevel(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);

	/** Makes the way off the main route harder step by step (TileStates R27-R33); broken doors last, where there is no passage. */
	TYPICALSHOOTER_API void Complicate(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);

	/**
	 * Generates a layout: BuildPlan, BuildWorkingLevel, Complicate, ..., all from FRandomStream(seed).
	 * Attempt K uses seed Seed + K; a plan that does not fit moves to the next attempt. OutLayout.Seed = the seed that worked. After
	 * MaxAttempts failures logs an error and returns false. OutAttempts (optional) = attempts made.
	 */
	TYPICALSHOOTER_API bool Generate(const FLevelRoomsParams& Params, int32 Seed, int32 MaxAttempts, FLevelRoomLayout& OutLayout,
		int32* OutAttempts = nullptr);
}
