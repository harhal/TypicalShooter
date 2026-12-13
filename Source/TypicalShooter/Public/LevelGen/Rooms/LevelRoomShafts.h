// Elevator shafts of a layered level: the entrance and the main exit are columns over every layer (LevelGenerationRules A1).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

namespace LevelRooms
{
	/** The cells of Hex on every layer of the layout's space, lowest first. */
	TYPICALSHOOTER_API TArray<FLevelCell> MakeShaftColumn(const FLevelRoomLayout& Layout, const FHhAxialCoord& Hex);

	/**
	 * A shaft block of Kind on a hex next to Anchor whose whole column is free, joined to Anchor by a door in State through
	 * a face of one of Anchor's cells (no stair cells). Spots are tried in random order. Returns the block id or INDEX_NONE.
	 */
	/** The layer a shaft's cab arrives from at the level's start: the shaft's layer farthest from its door's (the lowest on a tie). */
	TYPICALSHOOTER_API int32 GetCabArrivalLayer(const FLevelRoomLayout& Layout, int32 Shaft);

	TYPICALSHOOTER_API int32 AttachShaft(FLevelRoomLayout& Layout, int32 Anchor, ELevelRoomKind Kind, int32 Zone, ELevelDoorState State,
		FRandomStream& Random);
}
