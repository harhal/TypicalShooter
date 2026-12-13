// The space a tile of a role may take, in its prefab's own frame (LevelTiles R5).

#include "LevelGen/Tiles/LevelTileEnvelope.h"

#include "LevelGen/Tiles/LevelCoreTile.h"

namespace LevelTileEnvelopePrivate
{
	/** A chamfer prefab is 100 cm long (scaled to the chamfer by the builder). */
	constexpr double ChamferHalfLength = 50.0;
	/** Chamfer ends may overlap their neighbours by about a wall thickness. */
	constexpr double ChamferEndSpare = 40.0;
}

FBox LevelTileEnvelope::Get(const ELevelTileRole Role, const FLevelRoomGeometry& Geometry)
{
	using namespace LevelTileEnvelopePrivate;
	const double Spare = Geometry.TileSize * 0.1;
	const double Apothem = Geometry.TileSize / 2.0;
	const double Circumradius = Geometry.TileSize / UE_SQRT_3;
	const double Layer = Geometry.LayerHeight;
	const double HalfFace = Circumradius / 2.0 + Spare;
	const double WallHalfThickness = Geometry.TileSize / 4.0;
	const FVector Cell(Apothem + Spare, Circumradius + Spare, 0.0);
	switch (Role)
	{
	case ELevelTileRole::Floor:
	case ELevelTileRole::Grate:
		return FBox(-Cell - FVector(0.0, 0.0, Layer / 2.0), Cell + FVector(0.0, 0.0, Layer / 2.0));
	case ELevelTileRole::Ramp:
		return FBox(-Cell - FVector(0.0, 0.0, Layer / 2.0), Cell + FVector(0.0, 0.0, Layer + Spare));
	case ELevelTileRole::Stripe:
	case ELevelTileRole::DoorStripe:
		return FBox(FVector(-Spare, -HalfFace, -Spare), FVector(Apothem + Spare, HalfFace, Spare));
	case ELevelTileRole::Chamfer:
	{
		const double HalfLength = ChamferHalfLength + ChamferEndSpare;
		return FBox(FVector(-WallHalfThickness, -HalfLength, -Spare), FVector(WallHalfThickness, HalfLength, Layer + Spare));
	}
	case ELevelTileRole::Niche:
		return FBox(FVector(-Apothem - Spare, -HalfFace, -Spare), FVector(Spare, HalfFace, Layer + Spare));
	case ELevelTileRole::Decor:
		return FBox(FVector(-Apothem / 2.0, -HalfFace, -Spare), FVector(Apothem * (1.0 - DecorWallShare) + Spare, HalfFace, Layer + Spare));
	case ELevelTileRole::CornerDecor:
		return FBox(FVector(-Apothem / 2.0, -HalfFace / 2.0, -Spare), FVector(Circumradius * (1.0 - DecorWallShare) + Spare, HalfFace / 2.0, Layer + Spare));
	case ELevelTileRole::SpawnPoint:
	case ELevelTileRole::RewardPoint:
		// On the cell's floor, up to a layer.
		return FBox(-Cell - FVector(0.0, 0.0, Spare), Cell + FVector(0.0, 0.0, Layer + Spare));
	case ELevelTileRole::Pillar:
	{
		const double Half = Geometry.TileSize / 4.0;
		return FBox(FVector(-Half, -Half, -Spare), FVector(Half, Half, Layer * 2.0 + Spare));
	}
	default:
		// Wall, doorway, railing, wall niche: on the face.
		return FBox(FVector(-WallHalfThickness, -HalfFace, -Spare), FVector(WallHalfThickness, HalfFace, Layer + Spare));
	}
}

FBox LevelTileEnvelope::GetCore(const ULevelCoreTile& Core, const FLevelRoomGeometry& Geometry)
{
	FLevelRoomGeometry AtOrigin = Geometry;
	AtOrigin.Origin = FVector::ZeroVector;
	const FBox Floor = Get(ELevelTileRole::Floor, AtOrigin);
	const FVector Up(0.0, 0.0, Geometry.LayerHeight + Geometry.TileSize * 0.1);
	FBox Box(ForceInit);
	for (const FLevelCell& Cell : Core.GetCells(FLevelCell(0, 0, 0), 0))
	{
		const FVector Centre = AtOrigin.GetCellLocation(Cell) - AtOrigin.GetCellLocation(FLevelCell(0, 0, 0));
		Box += Floor.ShiftBy(Centre);
		Box += Centre + Up;
	}
	return Box;
}

FBox LevelTileEnvelope::GetFor(const ULevelTile& Tile, const FLevelRoomGeometry& Geometry)
{
	const ULevelCoreTile* Core = Cast<ULevelCoreTile>(&Tile);
	return Core ? GetCore(*Core, Geometry) : Get(Tile.Role, Geometry);
}
