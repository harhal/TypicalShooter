#include "LevelGen/LevelGeometry.h"

#include "HhGridFunctions.h"

FVector FLevelGeometry::GetTileLocation(const FHhAxialCoord& Tile, const int32 Level) const
{
	// Pointy-top grid: neighbours are sqrt(3) * circumradius apart; screen Y down = world +Y, so faces go clockwise by yaw.
	const float Circumradius = TileSize / UE_SQRT_3;
	const FVector2D Point = UHhGridFunctions::HexAxialCoordToPoint(Tile, Circumradius);
	return FVector(Point.X, Point.Y, Level * HeightStep);
}

float FLevelGeometry::GetFaceYaw(const EHexFace Face)
{
	return static_cast<float>(HexFaces::StepDegrees * static_cast<int32>(Face));
}
