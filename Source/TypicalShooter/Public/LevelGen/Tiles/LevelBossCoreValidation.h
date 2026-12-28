// Data validation of a boss arena's cores (ArenaCores R8): the arena has the shape of one, so one has to be there and be walkable.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

class ULevelBossArenaStyle;

namespace LevelBossCoreValidation
{
	/** Adds the problems of Style's height and of the cores of its tile set. */
	void Check(const ULevelBossArenaStyle& Style, TArray<FLevelTileIssue>& Issues);
}
