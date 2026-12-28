// Arena styles with made up cores for the ArenaCores tests.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HhGridFunctions.h"
#include "LevelGen/Rooms/LevelArenaOptions.h"

namespace ArenaCoresTest
{
	/** The entry the cores of MakeHexCore have in their tile set. */
	constexpr int32 HexEntry = 2;

	/** A hex of cells, three pillars around its middle: 7 cells for radius 1, 19 for 2. */
	inline FLevelArenaCoreOption MakeHexCore(const int32 Radius)
	{
		FLevelArenaCoreOption Core;
		Core.Entry = HexEntry;
		Core.Weight = 1.f;
		for (int32 Index = 0; Index < UHhGridFunctions::GetHexSpiralLength(Radius); ++Index)
		{
			const FHhAxialCoord Offset = UHhGridFunctions::MakeHexAxialCoordFromSpiral(Index);
			const bool bPillar = Offset == FHhAxialCoord(1, 0) || Offset == FHhAxialCoord(-1, 1) || Offset == FHhAxialCoord(0, -1);
			Core.Cells.Add({Offset, bPillar ? ELevelTileCellRole::Cover : ELevelTileCellRole::Free});
		}
		return Core;
	}

	inline FLevelArenaStyleOption MakeHexStyle(const int32 Radius, const ELevelRoomHeight Height = ELevelRoomHeight::OneLayer)
	{
		FLevelArenaStyleOption Style;
		Style.Height = Height;
		Style.Cores = {MakeHexCore(Radius)};
		return Style;
	}
}

#endif
