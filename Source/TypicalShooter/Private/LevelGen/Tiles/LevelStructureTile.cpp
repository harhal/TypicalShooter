#include "LevelGen/Tiles/LevelStructureTile.h"

ULevelStructureTile::ULevelStructureTile()
{
	Role = ELevelTileRole::Structure;
}

TArray<FLevelStructurePartPlacement> ULevelStructureTile::PlaceParts(const FLevelCell& Anchor, const int32 Steps) const
{
	return ALevelStructureTileActor::PlaceParts(Parts, Anchor, Steps);
}

FTransform ULevelStructureTile::GetPartTransform(const FLevelStructurePartPlacement& Placement, const FLevelRoomGeometry& Geometry)
{
	return ALevelStructureTileActor::GetPartTransform(Placement, Geometry);
}
