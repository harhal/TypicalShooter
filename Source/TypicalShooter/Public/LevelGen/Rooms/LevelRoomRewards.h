// Arena rewards and bonuses: reward spots, upgraded rewards, secret rooms, bonus elevators (LevelRooms R10, R11).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * After BuildPlan, before AssignDoors. Every arena (big and small, in block order) gets a Base reward on its most inner
	 * cell (quality: Big/SmallArenaQuality) and by chance an Upgraded reward on another cell. Then the level gets its counts
	 * (LevelGenerationRules A6): BonusElevatorCount bonus elevators (arenas in random order, at most one each, a shaft next
	 * to the arena, Elevator door, Elevator reward inside), then RewardRoomCount reward rooms (one free cell next to the
	 * host, Secret door, Secret reward inside): the host is a corridor / normal room with SideRewardRoomShare, else an arena
	 * (the other kind when one has no room), blocks of a kind in turns; reward and puzzle belong to the host block. Fewer
	 * only if no block has room (logged). Every bonus gets
	 * a puzzle (Params.Puzzles, ArenaPuzzles R9, at most one button puzzle per arena) that sets its quality (base +
	 * ArenaPuzzles::GetRewardStep; an elevator counts its boss); a PowerMechanisms puzzle gets its mechanisms on free arena
	 * cells.
	 */
	TYPICALSHOOTER_API void PlaceArenaRewards(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);
}
