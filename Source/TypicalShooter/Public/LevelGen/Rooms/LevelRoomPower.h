// What stands between the player and the branches of a working level: sources of power for its doors, rewards and elevators
// (TileStates R27-R29, R33). Pure steps over the layout, after the main route is known.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * Every bypass becomes a Mechanism door with its mechanism on the side of the lower zone; every reward above an arena's
	 * base one gets a puzzle in its host block (Params.Puzzles, ArenaPuzzles R9, at most one button puzzle per block) that
	 * sets its quality (base + ArenaPuzzles::GetEffort; an elevator counts its boss); a PowerMechanisms puzzle gets its
	 * mechanisms on free cells of the block.
	 */
	TYPICALSHOOTER_API void PlacePower(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);
}
