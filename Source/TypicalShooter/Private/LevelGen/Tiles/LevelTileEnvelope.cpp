// The space a tile of a role may take, in its prefab's own frame (LevelTiles R5).

#include "LevelGen/Tiles/LevelTileEnvelope.h"

#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"

FBox LevelTileEnvelope::Get(const ELevelTileRole Role, const FLevelRoomGeometry& Geometry)
{
	const ULevelGenSettings& Settings = ULevelGenSettings::Get();
	const double Spare = Geometry.TileSize * Settings.SpareShare;
	const double Apothem = Geometry.TileSize / 2.0;
	const double Circumradius = Geometry.TileSize / UE_SQRT_3;
	const double Layer = Geometry.LayerHeight;
	const double HalfFace = Circumradius / 2.0 + Spare;
	const double WallHalfThickness = Geometry.TileSize * Settings.WallThicknessShare / 2.0;
	const FVector Cell(Apothem + Spare, Circumradius + Spare, 0.0);
	switch (Role)
	{
	case ELevelTileRole::Floor:
		return FBox(-Cell - FVector(0.0, 0.0, Layer / 2.0), Cell + FVector(0.0, 0.0, Layer / 2.0));
	case ELevelTileRole::Elevator:
		return FBox(FVector(-Geometry.TileSize - Spare, -Circumradius - Spare, -Layer / 2.0),
			FVector(Geometry.TileSize + Spare, Circumradius + Spare, Layer + Spare));
	case ELevelTileRole::Cover:
		// Cover prefabs share one envelope and adapt their placement from the supplied neighbor context.
		return FBox(FVector(-Apothem - Spare, -HalfFace, -Spare), FVector(Apothem + Spare, HalfFace, Layer + Spare));
	case ELevelTileRole::ChamferCorner:
	case ELevelTileRole::ChamferHalf:
	{
		const ELevelChamferKind Kind = Role == ELevelTileRole::ChamferHalf ? ELevelChamferKind::Half : ELevelChamferKind::Corner;
		const double HalfLength = LevelCorridorOutline::GetLength(Kind) * Circumradius / 2.0 + Settings.ChamferEndSpare;
		return FBox(FVector(-WallHalfThickness, -HalfLength, -Spare), FVector(WallHalfThickness, HalfLength, Layer + Spare));
	}
	case ELevelTileRole::Shop:
	case ELevelTileRole::SpawnPoint:
	case ELevelTileRole::RewardPoint:
		// On the cell's floor, up to a layer.
		return FBox(-Cell - FVector(0.0, 0.0, Spare), Cell + FVector(0.0, 0.0, Layer + Spare));
	case ELevelTileRole::Exit:
		// An exit door with its sign, hologram and lamps on the cell's floor, up to a layer.
		return FBox(-Cell - FVector(0.0, 0.0, Layer / 2.0), Cell + FVector(0.0, 0.0, Layer + Spare));
	case ELevelTileRole::ElevatorCab:
		return FBox(-Cell - FVector(0.0, 0.0, Layer / 2.0), Cell + FVector(0.0, 0.0, Layer + Spare));
	case ELevelTileRole::Pillar:
	{
		const double Half = Geometry.TileSize * Settings.PillarWidthShare / 2.0;
		return FBox(FVector(-Half, -Half, -Spare), FVector(Half, Half, Layer * 2.0 + Spare));
	}
	default:
		// Wall, doorway, door: on the face.
		return FBox(FVector(-WallHalfThickness, -HalfFace, -Spare), FVector(WallHalfThickness, HalfFace, Layer + Spare));
	}
}

FBox LevelTileEnvelope::GetCore(const ALevelCoreTileActor& Core, const FLevelRoomGeometry& Geometry)
{
	FLevelRoomGeometry AtOrigin = Geometry;
	AtOrigin.Origin = FVector::ZeroVector;
	const FBox Floor = Get(ELevelTileRole::Floor, AtOrigin);
	const FVector Up(0.0, 0.0, Geometry.LayerHeight + Geometry.TileSize * ULevelGenSettings::Get().SpareShare);
	FBox Box(ForceInit);
	for (const FLevelCell& Cell : Core.GetCells(FLevelCell(0, 0, 0), 0))
	{
		const FVector Centre = AtOrigin.GetCellLocation(Cell) - AtOrigin.GetCellLocation(FLevelCell(0, 0, 0));
		Box += Floor.ShiftBy(Centre);
		Box += Centre + Up;
	}
	return Box;
}

FBox LevelTileEnvelope::GetFor(const ALevelTileActor& Tile, const FLevelRoomGeometry& Geometry)
{
	const ALevelCoreTileActor* Core = Cast<ALevelCoreTileActor>(&Tile);
	return Core ? GetCore(*Core, Geometry) : Get(Tile.TileRole, Geometry);
}
