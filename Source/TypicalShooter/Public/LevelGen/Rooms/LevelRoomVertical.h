// Vertical links of a layered level (LevelStructures R11-R14).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * Makes TallRoomChance of the normal rooms and big arenas whose cells all have free cells above two layers high: those
	 * cells become their air. Own stream of the layout seed; after the plan is complete, so nothing is placed in the air.
	 */
	TYPICALSHOOTER_API void RaiseTallRooms(FLevelRoomLayout& Layout, float TallRoomChance);

	/**
	 * Overlooks: every face of a normal room / corridor cell (no stairs) towards the air of a tall room of the same or an
	 * earlier zone, so the jump down skips no big arena (R14). Other faces to the air stay walls.
	 */
	TYPICALSHOOTER_API void FindOverlooks(FLevelRoomLayout& Layout);

	/**
	 * Grates: GrateShare of the floors between two blocks (the cell and the one below are blocks' cells, neither a stair
	 * cell nor a secret room's) become grates. Own stream of the layout seed, a roll per candidate.
	 */
	TYPICALSHOOTER_API void PlaceGrates(FLevelRoomLayout& Layout, float GrateShare);
}
