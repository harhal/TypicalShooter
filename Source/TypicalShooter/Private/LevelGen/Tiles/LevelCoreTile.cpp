#include "LevelGen/Tiles/LevelCoreTile.h"

#include "LevelGen/Tiles/LevelCoreFootprint.h"

ULevelCoreTile::ULevelCoreTile()
{
	Role = ELevelTileRole::Core;
}

TArray<FLevelCell> ULevelCoreTile::GetCells(const FLevelCell& Anchor, const int32 Steps) const
{
	return LevelCoreFootprint::GetCells(Footprint, Anchor, Steps);
}
