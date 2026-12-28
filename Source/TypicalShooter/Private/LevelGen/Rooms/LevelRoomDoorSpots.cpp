#include "LevelGen/Rooms/LevelRoomDoorSpots.h"

TArray<FLevelDoorSpot> LevelRooms::FindDoorSpots(const FLevelRoomLayout& Layout, const int32 Anchor, const ELevelAttachDirs Dirs, FRandomStream& Random,
	const int32 OnlyFace, const int32 OnlyLayer)
{
	TArray<FLevelDoorSpot> Spots;
	const int32 FirstDir = Dirs == ELevelAttachDirs::Vertical ? HexFaces::Num : 0;
	const int32 NumDirs = Dirs == ELevelAttachDirs::Faces ? HexFaces::Num : LevelCells::NumDirs;
	for (const FLevelCell& Cell : Layout.Blocks[Anchor].Cells)
	{
		if (Layout.IsStairCell(Cell) || Layout.IsRampCell(Cell) || Layout.IsBlockingCell(Cell) || (OnlyLayer != INDEX_NONE && Cell.Layer != OnlyLayer))
		{
			continue;
		}
		for (int32 Dir = FirstDir; Dir < NumDirs; ++Dir)
		{
			if ((OnlyFace == INDEX_NONE || Dir == OnlyFace) && Layout.IsFree(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Dir))))
			{
				Spots.Add({Cell, LevelCells::FromIndex(Dir)});
			}
		}
	}
	for (int32 Index = Spots.Num() - 1; Index > 0; --Index)
	{
		Spots.Swap(Index, Random.RandRange(0, Index));
	}
	return Spots;
}
