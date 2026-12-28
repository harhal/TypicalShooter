// Puts the big and the small arenas into the plan (LevelRooms R5, R9, ArenaCores R1-R3): the style and its cores first, then
// the place. Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * The big arena ending Zone, as high as its style asks where that fits. A style with cores gives it the shape of one of
	 * them, tried in the style's order; a two layer style or one without cores grows a room. INDEX_NONE if none fits.
	 */
	TYPICALSHOOTER_API int32 PlaceBigArena(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, int32 Zone, FRandomStream& Random);

	/** Hangs the small arenas off random corridors, inside the level's edge; fewer if they do not fit. */
	TYPICALSHOOTER_API void PlaceSmallArenas(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random);
}
