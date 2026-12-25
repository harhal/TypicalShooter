#include "LevelGen/Tiles/LevelCellsTileActor.h"

TArray<FLevelCell> ALevelCellsTileActor::GetCells(const FLevelCell& Anchor, const int32 Steps) const
{
	TArray<FLevelCell> Result;
	for (const FLevelPlacedTileCell& Placed : GetPlacedCells(Anchor, Steps))
	{
		Result.Add(Placed.Cell);
	}
	return Result;
}

TArray<FLevelPlacedTileCell> ALevelCellsTileActor::GetPlacedCells(const FLevelCell& Anchor, const int32 Steps) const
{
	return LevelTileCells::Place(Cells, Anchor, Steps);
}
