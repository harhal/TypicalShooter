// Recycling stations of a layered level (ServiceRobots R6): an arena's encounter names the kinds of stations its robots need. Each
// stands in the corner chamfer nearest to the arena on foot: the chamfer gets its style's variant with a station slot, the slot
// one of the style's stations of the kind. Planned on every machine, the station spawned by the server and replicated.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

struct FLevelCellOccupancy;
struct FLevelRoomGeometry;
struct FLevelRoomPiece;
class ARecyclingStation;
class ULevelRoomStyle;
class ULevelTileSet;
class URecyclingStationType;

/** A station and the slot it stands in. */
struct TYPICALSHOOTER_API FLevelStationSpot
{
	TSubclassOf<ARecyclingStation> Station;
	FTransform Place;
	/** The arena whose robots it is for. */
	int32 Arena = INDEX_NONE;
	/** Index of its chamfer among the level's pieces. */
	int32 Piece = INDEX_NONE;
};

namespace LevelRoomStations
{
	/**
	 * A chamfer for every station the styles of the arenas ask for (Styles: by block), marked in Pieces (FLevelRoomPiece::bStation).
	 * In a room with a puzzle a chamfer that has slots for triggers is taken last. None near: the arena has no station.
	 */
	TYPICALSHOOTER_API TArray<FLevelStationSpot> Place(const FLevelRoomLayout& Layout, const TArray<TObjectPtr<const ULevelRoomStyle>>& Styles,
		const FLevelCellOccupancy& Occupancy, const FLevelRoomGeometry& Geometry, TArray<FLevelRoomPiece>& Pieces);

	/** One of Set's stations of this kind by weight, from Seed; null if it has none. */
	TYPICALSHOOTER_API UClass* PickStation(const ULevelTileSet& Set, const URecyclingStationType& Type, int32 Seed);

	/** Server: the stations in their slots. */
	TYPICALSHOOTER_API TArray<AActor*> Spawn(AActor& Owner, const TArray<FLevelStationSpot>& Spots);
}
