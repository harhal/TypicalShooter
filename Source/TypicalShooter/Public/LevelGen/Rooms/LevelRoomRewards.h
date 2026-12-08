// Arena rewards and bonuses: reward spots, upgraded rewards, secret rooms, bonus elevators (LevelRooms R10, R11).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * After BuildPlan, before AssignDoors. Every arena (big and small, in block order) gets a Base reward on its most inner
	 * cell (quality: Big/SmallArenaQuality), then rolls its three bonuses independently: an Upgraded reward on another
	 * cell, a Secret room (one free cell next to the arena, Secret door, reward inside) and a BonusElevator (one free cell
	 * next to the arena, Elevator door, Elevator reward inside). Every bonus gets a puzzle (Params.Puzzles, ArenaPuzzles R9)
	 * that sets its quality (base + ArenaPuzzles::GetRewardStep; an elevator counts its boss); a PowerMechanisms puzzle gets
	 * its mechanisms on free arena cells. A room bonus with no free cell next to the arena is skipped. All rolls are made
	 * whether or not they fit (stable random sequence).
	 */
	TYPICALSHOOTER_API void PlaceArenaRewards(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);

	/**
	 * After AssignDoors: trigger slots for every puzzle but PowerMechanisms (ArenaPuzzles R1): Spec.TriggerCount wall faces
	 * of its arena's cells (a face to another block or outside, no door on it), each used once per level; cells without
	 * rewards, mechanisms or doors first, then cells holding fewer triggers. Fewer walls = fewer triggers (TriggerCount
	 * follows).
	 */
	TYPICALSHOOTER_API void PlaceArenaPuzzleTriggers(FLevelRoomLayout& Layout, FRandomStream& Random);
}
