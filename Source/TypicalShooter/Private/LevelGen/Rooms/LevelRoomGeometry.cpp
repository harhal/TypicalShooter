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
	return Origin + FVector(Hex.X, Hex.Y, Cell.Layer * LayerHeight);
}

FTransform FLevelRoomGeometry::GetFaceTransform(const FLevelCell& Cell, const ELevelCellDir Face) const
{
	const float Yaw = FLevelGeometry::GetFaceYaw(LevelCells::ToFace(Face));
	const FRotator Rotation(0.f, Yaw, 0.f);
	return FTransform(Rotation, GetCellLocation(Cell) + Rotation.Vector() * (TileSize * 0.5f));
}

FTransform FLevelRoomGeometry::GetCornerTransform(const FLevelCell& Cell, const int32 Corner) const
{
	const FVector2D Point = LevelCorridorOutline::GetCorner(Corner) * (TileSize / UE_SQRT_3);
	const FRotator Rotation(0.0, FMath::RadiansToDegrees(FMath::Atan2(Point.Y, Point.X)), 0.0);
	return FTransform(Rotation, GetCellLocation(Cell) + FVector(Point, 0.0));
}

FTransform FLevelRoomGeometry::PullTowardsCentre(const FLevelCell& Cell, const FTransform& Edge, const double Share) const
{
	FTransform Result = Edge;
	Result.SetLocation(FMath::Lerp(GetCellLocation(Cell), Edge.GetLocation(), Share));
	return Result;
}

FTransform FLevelRoomGeometry::GetChamferTransform(const FLevelCell& Cell, const FLevelChamfer& Chamfer, const int32 Layers) const
{
	const double Circumradius = TileSize / UE_SQRT_3;
	const FVector2D Along = Chamfer.End - Chamfer.Start;
	const FVector2D Middle = (Chamfer.Start + Chamfer.End) * 0.5 * Circumradius;
	const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Along.X, -Along.Y));
	return FTransform(FRotator(0.0, Yaw, 0.0), GetCellLocation(Cell) + FVector(Middle.X, Middle.Y, 0.0),
		FVector(1.0, Along.Size() * Circumradius / ULevelGenSettings::Get().ChamferPrefabLength, static_cast<double>(Layers)));
}

FLevelCell FLevelRoomGeometry::FindCell(const FVector& Location) const
{
	const FVector Local = Location - Origin;
	const FHhAxialCoord Hex = UHhGridFunctions::PointToHexAxialCoord(FVector2D(Local.X, Local.Y), TileSize / UE_SQRT_3);
	return FLevelCell(Hex, FMath::FloorToInt32(Local.Z / LayerHeight));
}
