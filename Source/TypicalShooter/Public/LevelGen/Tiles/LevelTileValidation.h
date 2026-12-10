// Checks of level tiles (LevelTiles R6).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"

class ULevelTile;

enum class ELevelTileIssueSeverity : uint8
{
	Warning,
	Error,
};

struct TYPICALSHOOTER_API FLevelTileIssue
{
	ELevelTileIssueSeverity Severity = ELevelTileIssueSeverity::Error;
	FString Message;
};

/** A prefab spawned and measured in its own frame. */
struct TYPICALSHOOTER_API FLevelTileMeasure
{
	/** Bounds of its components; invalid = nothing to see. */
	FBox Bounds = FBox(ForceInit);
	/** Some component blocks pawns. */
	bool bBlocksPawn = false;
};

namespace LevelTileValidation
{
	/**
	 * Issues of Tile: no prefab; a filter or weight that never lets it be picked. With Measure (null = not measured):
	 * no geometry; geometry out of the role's envelope; a floor / grate whose top is off the origin; a floor / ramp /
	 * grate that does not block pawns.
	 */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> Check(const ULevelTile& Tile, const FLevelTileMeasure* Measure, const FLevelRoomGeometry& Geometry);

	/** Check with the prefab loaded and measured in World (not measured if it does not load or is not an actor). */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> CheckInWorld(UWorld& World, const ULevelTile& Tile, const FLevelRoomGeometry& Geometry);
}
