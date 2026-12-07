#include "LevelGen/Rooms/LevelRoomGeometry.h"

#include "HhGridFunctions.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelGeometry.h"

FLevelRoomGeometry FLevelRoomGeometry::FromSettings()
{
	const ULevelGenSettings* Settings = GetDefault<ULevelGenSettings>();
	return FLevelRoomGeometry{Settings->TileSize, Settings->LayerHeight};
}

FVector FLevelRoomGeometry::GetCellLocation(const FLevelCell& Cell) const
{
	const FVector Hex = FLevelGeometry{TileSize, 1.f}.GetTileLocation(Cell.Hex, 0);
	return FVector(Hex.X, Hex.Y, Cell.Layer * LayerHeight);
}

FTransform FLevelRoomGeometry::GetFaceTransform(const FLevelCell& Cell, const ELevelCellDir Face) const
{
	const float Yaw = FLevelGeometry::GetFaceYaw(LevelCells::ToFace(Face));
	const FRotator Rotation(0.f, Yaw, 0.f);
	return FTransform(Rotation, GetCellLocation(Cell) + Rotation.Vector() * (TileSize * 0.5f));
}

FLevelCell FLevelRoomGeometry::FindCell(const FVector& Location) const
{
	const FHhAxialCoord Hex = UHhGridFunctions::PointToHexAxialCoord(FVector2D(Location.X, Location.Y), TileSize / UE_SQRT_3);
	return FLevelCell(Hex, FMath::FloorToInt32(Location.Z / LayerHeight));
}
