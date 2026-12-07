// The generated layout of a level: everything the builder needs, filled step by step (LevelGeneration R5-R12).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelGraph.h"
#include "LevelGen/LevelLayoutHeights.h"
#include "LevelGen/LevelLayoutPoints.h"
#include "LevelGen/LevelLayoutTemplates.h"
#include "LevelLayout.generated.h"

/** What stands on a face between two tiles, or between a tile and the outside (R10). */
UENUM(BlueprintType)
enum class ELevelEdgeKind : uint8
{
	/** Closed face between two tiles (any height difference). */
	Wall,
	/** Open face, floors level on both sides (ramps are part of the tiles). */
	Passage,
	/** Open face, floors one step apart: jump up, drop down. */
	Ledge,
	/** Outer face of the level. */
	Border,
	EntranceGate,
	ExitGate,
};

/** One face of the layout, listed once: from Tile through Face. Floors are in height steps; outside = Tile's floor. */
struct FLevelEdge
{
	FHhAxialCoord Tile;
	EHexFace Face = EHexFace::Right;
	ELevelEdgeKind Kind = ELevelEdgeKind::Wall;
	int32 FloorHere = 0;
	int32 FloorThere = 0;
};

struct FLevelLayout
{
	/** Seed the layout was generated from. */
	int32 Seed = 0;
	FLevelPoints Points;
	FLevelGraph Graph;
	FLevelHeights Heights;
	FLevelPlacements Placements;
	TArray<FLevelEdge> Edges;

	/** Tiles of the shortest paths from the entrance to every exit. */
	TArray<FHhAxialCoord> MainPath;
	TArray<FHhAxialCoord> SpawnTiles;
	TArray<FHhAxialCoord> ContainerTiles;
};
