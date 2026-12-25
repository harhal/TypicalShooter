#include "LevelGen/Tiles/LevelStructureTileActor.h"

#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Tiles/LevelCoreFootprint.h"

ALevelStructureTileActor::ALevelStructureTileActor()
{
	TileRole = ELevelTileRole::Structure;
}

TArray<FLevelStructurePartPlacement> ALevelStructureTileActor::PlaceParts(const TArray<FLevelStructurePart>& Parts, const FLevelCell& Anchor,
	const int32 Steps)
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

FTransform ALevelStructureTileActor::GetPartTransform(const FLevelStructurePartPlacement& Placement, const FLevelRoomGeometry& Geometry)
{
	return FTransform(FRotator(0.f, FLevelGeometry::GetFaceYaw(Placement.Face), 0.f), Geometry.GetCellLocation(Placement.Cell));
}
