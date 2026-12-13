// Arena rewards and bonuses: reward spots, upgraded rewards, secret rooms, bonus elevators (LevelRooms R10, R11).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * After BuildPlan, before AssignDoors. Every arena (big and small, in block order) gets a Base reward on its most inner
	 * cell (quality: Big/SmallArenaQuality), then rolls its two bonuses independently: an Upgraded reward on another cell
	 * and a Secret room (one free cell next to the arena, Secret door, reward inside). Then the level gets
	 * BonusElevatorCount bonus elevators (LevelGenerationRules A6): arenas in random order, at most one each, a shaft next
	 * to the arena (Elevator door, Elevator reward inside); fewer only if no arena has room (logged). Every bonus gets a
	 * puzzle (Params.Puzzles, ArenaPuzzles R9) that sets its quality (base + ArenaPuzzles::GetRewardStep; an elevator counts
	 * its boss); a PowerMechanisms puzzle gets its mechanisms on free arena cells. A secret room with no free cell next to
	 * the arena is skipped; the arena's rolls are made whether or not it fits (stable random sequence).
	 */
	TYPICALSHOOTER_API void PlaceArenaRewards(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);
}
