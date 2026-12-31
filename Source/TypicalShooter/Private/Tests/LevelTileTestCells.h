// Cells for test cores: a boss arena has the shape of its core (ArenaCores R1).

#pragma once

#include "CoreMinimal.h"
#include "HhGridFunctions.h"
#include "LevelGen/Tiles/LevelTileCell.h"

namespace LevelTileTestCells
{
	/** A hex of 19 Free cells. */
	inline TArray<FLevelTileCell> MakeFloor()
	{
		TArray<FLevelTileCell> Cells;
		for (int32 Index = 0; Index < UHhGridFunctions::GetHexSpiralLength(2); ++Index)
		{
			Cells.Add({UHhGridFunctions::MakeHexAxialCoordFromSpiral(Index), ELevelTileCellRole::Free});
		}
		return Cells;
	}
}
