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
		return FBox(-Cell - FVector(0.0, 0.0, Layer / 2.0), Cell + FVector(0.0, 0.0, Layer / 2.0));
	case ELevelTileRole::Elevator:
		return FBox(FVector(-Geometry.TileSize - Spare, -Circumradius - Spare, -Layer / 2.0),
			FVector(Geometry.TileSize + Spare, Circumradius + Spare, Layer + Spare));
	case ELevelTileRole::Cover:
		// Cover prefabs share one envelope and adapt their placement from the supplied neighbor context.
		return FBox(FVector(-Apothem - Spare, -HalfFace, -Spare), FVector(Apothem + Spare, HalfFace, Layer + Spare));
	case ELevelTileRole::Chamfer:
	{
		const double HalfLength = ChamferHalfLength + ChamferEndSpare;
		return FBox(FVector(-WallHalfThickness, -HalfLength, -Spare), FVector(WallHalfThickness, HalfLength, Layer + Spare));
	}
	case ELevelTileRole::PuzzleTarget:
	case ELevelTileRole::PuzzleDestructible:
	case ELevelTileRole::PuzzleButton:
		// Round its slot on a tile, a cover or a core.
		return FBox(FVector(-WallHalfThickness), FVector(WallHalfThickness));
	case ELevelTileRole::Mechanism:
	case ELevelTileRole::ShopOffer:
	case ELevelTileRole::Container:
	case ELevelTileRole::SpawnPoint:
	case ELevelTileRole::RewardPoint:
		// On the cell's floor, up to a layer.
		return FBox(-Cell - FVector(0.0, 0.0, Spare), Cell + FVector(0.0, 0.0, Layer + Spare));
	case ELevelTileRole::Exit:
		// An exit door with its sign, hologram and lamps on the cell's floor, up to a layer.
		return FBox(-Cell - FVector(0.0, 0.0, Layer / 2.0), Cell + FVector(0.0, 0.0, Layer + Spare));
	case ELevelTileRole::Lift:
		// A platform on the lower floor, gates and lamps in the openings of both layers.
		return FBox(-Cell - FVector(0.0, 0.0, Layer / 2.0), Cell + FVector(0.0, 0.0, Layer * 2.0 + Spare));
	case ELevelTileRole::ElevatorCab:
		return FBox(-Cell - FVector(0.0, 0.0, Layer / 2.0), Cell + FVector(0.0, 0.0, Layer + Spare));
	case ELevelTileRole::Pillar:
	{
		const double Half = Geometry.TileSize / 4.0;
		return FBox(FVector(-Half, -Half, -Spare), FVector(Half, Half, Layer * 2.0 + Spare));
	}
	default:
		// Wall, doorway, door, puzzle lamps: on the face.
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
