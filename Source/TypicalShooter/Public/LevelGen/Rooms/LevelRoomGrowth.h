// How the plan looks for room: along the corridors of a zone, growing the zone a little when nothing fits, and a little past
// the level's edge when there is none inside (LevelRooms R5, ArenaCores R15). Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/** Tries to place something; the new block's id or INDEX_NONE, the layout then unchanged. */
	using FPlace = TFunctionRef<int32()>;
	/** The same at the given corridor. */
	using FPlaceAtCorridor = TFunctionRef<int32(int32 /*Corridor*/)>;

	/** The corridors of Zone, of every zone if it is INDEX_NONE. */
	TYPICALSHOOTER_API TArray<int32> FindCorridors(const FLevelRoomLayout& Layout, int32 Zone);

	/** One more corridor attached to a random one of Corridors (no normal rooms, BiomeSettings R10); INDEX_NONE if it did not fit. */
	TYPICALSHOOTER_API int32 GrowZoneCorridor(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, int32 Zone, const TArray<int32>& Corridors,
		FRandomStream& Random);

	/** Place inside the level's edge, else a little past it. */
	TYPICALSHOOTER_API int32 PlaceInsideFirst(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FPlace Place);

	/** Place at the zone's corridor farthest from the entrance where it fits. */
	TYPICALSHOOTER_API int32 PlaceAtFarCorridor(const FLevelRoomLayout& Layout, int32 Zone, FPlaceAtCorridor Place);

	/** PlaceAtFarCorridor; while it does not fit the zone grows one more corridor (ZoneExtraGrowth times at most). */
	TYPICALSHOOTER_API int32 PlaceGrowingZone(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, int32 Zone, FRandomStream& Random,
		FPlaceAtCorridor Place);
}
