#include "LevelGen/Tiles/LevelStructureTile.h"

#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Tiles/LevelCoreFootprint.h"

ULevelStructureTile::ULevelStructureTile()
{
	Role = ELevelTileRole::Structure;
}

TArray<FLevelStructurePartPlacement> ULevelStructureTile::PlaceParts(const FLevelCell& Anchor, const int32 Steps) const
{
	TArray<FLevelStructurePartPlacement> Placed;
	for (int32 Index = 0; Index < Parts.Num(); ++Index)
	{
		const FLevelStructurePart& Part = Parts[Index];
		const FHhAxialCoord Offset = LevelCoreFootprint::Rotate(Part.Offset, Steps);
		FLevelStructurePartPlacement& Placement = Placed.AddDefaulted_GetRef();
		Placement.Part = Index;
		Placement.Prefab = Part.Prefab;
		Placement.Cell = FLevelCell(Anchor.Hex.CellCoord.X + Offset.CellCoord.X, Anchor.Hex.CellCoord.Y + Offset.CellCoord.Y, Anchor.Layer);
		Placement.Face = HexFaces::FromIndex(Part.Facing + Steps);
	}
	return Placed;
}

FTransform ULevelStructureTile::GetPartTransform(const FLevelStructurePartPlacement& Placement, const FLevelRoomGeometry& Geometry)
{
	return FTransform(FRotator(0.f, FLevelGeometry::GetFaceYaw(Placement.Face), 0.f), Geometry.GetCellLocation(Placement.Cell));
}
