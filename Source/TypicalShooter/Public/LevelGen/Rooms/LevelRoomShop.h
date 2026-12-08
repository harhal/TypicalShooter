// The shop room of a layered level (LevelStructures R8).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelRoomsParams;

namespace LevelRooms
{
	/**
	 * Attaches the level's one shop: a ShopSize dead end behind an unlocked door to a corridor of zone ShopZone (any zone if
	 * -1 or none fits), from its own stream of the layout seed. After the doors are assigned, so nothing locks it and the
	 * route stays as it was. False if no corridor takes it.
	 */
	TYPICALSHOOTER_API bool PlaceShop(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params);
}
