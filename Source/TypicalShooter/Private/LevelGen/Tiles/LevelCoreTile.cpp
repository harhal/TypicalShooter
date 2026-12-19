#include "LevelGen/Tiles/LevelCoreTile.h"

ULevelCoreTile::ULevelCoreTile()
{
	Role = ELevelTileRole::Core;
}

TArray<FLevelCell> ULevelCoreTile::GetCells(const FLevelCell& Anchor, const int32 Steps) const
{
	TArray<FLevelCell> Result;
	for (const FLevelPlacedTileCell& Placed : GetPlacedCells(Anchor, Steps))
	{
		Result.Add(Placed.Cell);
	}
	return Result;
}

TArray<FLevelPlacedTileCell> ULevelCoreTile::GetPlacedCells(const FLevelCell& Anchor, const int32 Steps) const
{
	return LevelTileCells::Place(Cells, Anchor, Steps);
}
