// Checks of level tiles (LevelTiles R6).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelSlots.h"

class ULevelTileSet;
class ULevelTheme;
class ULevelBiome;
class ULevelRoomStyle;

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
	/** Its themed part does (a door's frame). */
	bool bThemedPartBlocksPawn = false;
	/** Its puzzle trigger slots (PuzzleSlots R1). */
	TArray<FLevelTileSlot> Slots;
	/** Its reward and spawn points (LevelGenerationRules B4). */
	FLevelTilePoints Points;
};

namespace LevelTileValidation
{
	/**
	 * Issues of Tile (a class's default object or an instance): not of its role's native class. With Measure (null = not measured):
	 * no geometry; geometry out of the role's envelope; a floor / grate whose top is off the origin; a floor / ramp /
	 * grate that does not block pawns; a door without its frame. Cores (LevelGenerationRules B1, B6): a footprint without its
	 * anchor or not connected; geometry or points out of the footprint; a shop / reward room core without a reward point.
	 */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> Check(const ALevelTileActor& Tile, const FLevelTileMeasure* Measure, const FLevelRoomGeometry& Geometry);

	/** Check of the class's default object, measured in World. */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> CheckInWorld(UWorld& World, TSubclassOf<ALevelTileActor> TileClass, const FLevelRoomGeometry& Geometry);

	/** An error for a tile in the group of another role (TileActor R4). Warnings: empty entries; roles the builder needs without a general tile (such pieces are left out). */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> CheckSet(const ULevelTileSet& Set);

	/** Warnings: a colour the theme sets that its master material has no Theme.* parameter for. */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> CheckTheme(const ULevelTheme& Theme);

	/** Errors (BiomeSettings R8): no tile set; no usable tile for a role the style's rooms are built of (floor, wall,
	 *  doorway, chamfer, elevator; arenas: cover too). */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> CheckStyle(const ULevelRoomStyle& Style);

	/** Checks across a biome's styles: the cores of its shop and reward room styles carry reward points. */
	TYPICALSHOOTER_API TArray<FLevelTileIssue> CheckBiome(const ULevelBiome& Biome);

#if WITH_EDITOR
	/** Issues into a data validation context: errors make it Invalid, warnings are only reported. */
	TYPICALSHOOTER_API EDataValidationResult Report(const TArray<FLevelTileIssue>& Issues, class FDataValidationContext& Context);
#endif
}
