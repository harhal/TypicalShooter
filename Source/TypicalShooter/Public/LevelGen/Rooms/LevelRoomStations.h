// Recycling stations on the arenas of a layered level (ServiceRobots R6): the encounter names them, here each gets a cell by a
// wall. The places are pure (the same on every machine), the stations are spawned by the server and replicated.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "Templates/SubclassOf.h"

struct FLevelCellOccupancy;
struct FLevelRoomGeometry;
class ULevelRoomStyle;

struct TYPICALSHOOTER_API FLevelStationSpot
{
	TSubclassOf<AActor> Station;
	FLevelCell Cell;
	/** Where its open side (+X) looks: away from the walls of its cell, degrees. */
	double Yaw = 0.0;
};

namespace LevelRoomStations
{
	/** By block: the stations its arena style's encounter asks for. */
	TYPICALSHOOTER_API TArray<TArray<TSubclassOf<AActor>>> GetWanted(const TArray<const ULevelRoomStyle*>& BlockStyles);

	/**
	 * A cell for every wanted station (by block), where there is one: free, on the arena's lowest floor, with a wall behind it
	 * and the arena before it, no reward, mechanism or ramp in it, away from the doors where the arena is big enough. A station
	 * is small beside a cell: one walks around it. Takes the cells; called before the spawn point tiles and the cover,
	 * one cell is left for the former.
	 */
	TYPICALSHOOTER_API TArray<FLevelStationSpot> Place(const FLevelRoomLayout& Layout, const TArray<TArray<TSubclassOf<AActor>>>& Wanted,
		FLevelCellOccupancy& Occupancy);

	/** Server: the stations on their places; nothing on a client. */
	TYPICALSHOOTER_API TArray<AActor*> Spawn(AActor& Owner, const TArray<FLevelStationSpot>& Spots, const FLevelRoomGeometry& Geometry);
}
