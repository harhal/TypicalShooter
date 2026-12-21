// Shared helpers of the core tests (CoreEditor).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileCell.h"

namespace LevelCoresTest
{
	/** Every offset as a Solid cell, in order: a plain footprint. */
	inline TArray<FLevelTileCell> MakeSolid(const TArray<FHhAxialCoord>& Offsets)
	{
		TArray<FLevelTileCell> Cells;
		for (const FHhAxialCoord& Offset : Offsets)
		{
			Cells.Add({Offset, ELevelTileCellRole::Solid});
		}
		return Cells;
	}
}

#endif
