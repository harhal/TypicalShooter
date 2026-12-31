// Data validation of a boss arena's cores (ArenaCores R8, BossCentaur R29): the arena has the shape of one, so one has to be there, be
// walkable and have the pillars and the straight runs its boss needs.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

class ULevelBossArenaStyle;
struct FLevelArenaCoreOption;

namespace LevelBossCoreValidation
{
	TYPICALSHOOTER_API int32 CountPillars(const FLevelArenaCoreOption& Core);

	/** Directions of the grid (of three) with a straight row of at least MinCells passable cells. */
	TYPICALSHOOTER_API int32 CountRunDirections(const FLevelArenaCoreOption& Core, int32 MinCells);

	/** Adds the problems of Style's height and of the cores of its tile set. */
	void Check(const ULevelBossArenaStyle& Style, TArray<FLevelTileIssue>& Issues);
}
