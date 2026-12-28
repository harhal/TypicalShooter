// Cells for test cores: an arena has the shape of its core (ArenaCores R1), so a core for one brings the floor too.

#pragma once

#include "CoreMinimal.h"
#include "HhGridFunctions.h"
#include "LevelGen/Tiles/LevelTileCell.h"

namespace LevelTileTestCells
{
	/** Middle and Free cells around it: 19 cells in all. */
	inline TArray<FLevelTileCell> WithFloorAround(const TArray<FLevelTileCell>& Middle)
	{
		TArray<FLevelTileCell> Cells = Middle;
		for (int32 Index = 0; Index < UHhGridFunctions::GetHexSpiralLength(2); ++Index)
		{
			const FHhAxialCoord Offset = UHhGridFunctions::MakeHexAxialCoordFromSpiral(Index);
			if (!Middle.ContainsByPredicate([&Offset](const FLevelTileCell& Cell) { return Cell.Offset == Offset; }))
			{
				Cells.Add({Offset, ELevelTileCellRole::Free});
			}
		}
		return Cells;
	}
}
