#include "LevelGen/Tiles/LevelCellsTile.h"

TArray<FLevelCell> ULevelCellsTile::GetCells(const FLevelCell& Anchor, const int32 Steps) const
{
	TArray<FLevelCell> Result;
	for (const FLevelPlacedTileCell& Placed : GetPlacedCells(Anchor, Steps))
	{
		Result.Add(Placed.Cell);
	}
	return Result;
}

TArray<FLevelPlacedTileCell> ULevelCellsTile::GetPlacedCells(const FLevelCell& Anchor, const int32 Steps) const
{
	return LevelTileCells::Place(Cells, Anchor, Steps);
}
