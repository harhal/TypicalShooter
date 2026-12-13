// Checks of level tiles (LevelTiles R6).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelTriggerSlots.h"

class ULevelTile;
class ULevelTileSet;
class ULevelTileStyle;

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
	/** Its puzzle trigger slots (PuzzleSlots R1). */
	TArray<FLevelTileTriggerSlot> Slots;
	/** Its reward and spawn points (LevelGenerationRules B4). */
	FLevelTilePoints Points;
};

namespace LevelTileValidation
{
	/**
	 * Issues of Tile: no prefab; a filter or weight that never lets it be picked. With Measure (null = not measured):
	 * no geometry; geometry out of the role's envelope; a floor / grate whose top is off the origin; a floor / ramp /
	 * grate that does not block pawns. Cores (LevelGenerationRules B1, B6): not a core tile asset; a footprint without its
	 * anchor or not connected; geometry or points out of the footprint; a shop / reward room core without a reward point.
	 */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> Check(const ULevelTile& Tile, const FLevelTileMeasure* Measure, const FLevelRoomGeometry& Geometry);

	/** Check with the prefab loaded and measured in World (not measured if it does not load or is not an actor). */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> CheckInWorld(UWorld& World, const ULevelTile& Tile, const FLevelRoomGeometry& Geometry);

	/** Warnings: empty entries; roles the builder needs without a general tile (they come from the biome's fields). */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> CheckSet(const ULevelTileSet& Set);

	/** Warnings: a colour the style sets that one of its materials has no Theme.* parameter for. */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> CheckStyle(const ULevelTileStyle& Style);

#if WITH_EDITOR
	/** Issues into a data validation context: errors make it Invalid, warnings are only reported. */
	TYPICALSHOOTER_API EDataValidationResult Report(const TArray<FLevelTileIssue>& Issues, class FDataValidationContext& Context);
#endif
}
