#include "LevelGen/LevelGeometry.h"

#include "HhGridFunctions.h"
#include "LevelGen/LevelLayout.h"

FVector FLevelGeometry::GetTileLocation(const FHhAxialCoord& Tile, const int32 Level) const
{
	// Pointy-top grid: neighbours are sqrt(3) * circumradius apart; screen Y down = world +Y, so faces go clockwise by yaw.
	const float Circumradius = TileSize / UE_SQRT_3;
	const FVector2D Point = UHhGridFunctions::HexAxialCoordToPoint(Tile, Circumradius);
	return FVector(Point.X, Point.Y, Level * HeightStep);
}

FTransform FLevelGeometry::GetTileTransform(const FHhAxialCoord& Tile, const int32 Level, const int32 Rotation) const
{
	return FTransform(FRotator(0.f, 60.f * Rotation, 0.f), GetTileLocation(Tile, Level));
}

FTransform FLevelGeometry::GetEdgeTransform(const FLevelEdge& Edge) const
{
	const float FaceYaw = GetFaceYaw(Edge.Face);
	const FVector Centre = GetTileLocation(Edge.Tile, 0) + FRotator(0.f, FaceYaw, 0.f).Vector() * (TileSize * 0.5f);
	const int32 LowerFloor = FMath::Min(Edge.FloorHere, Edge.FloorThere);
	const float Yaw = Edge.FloorThere > Edge.FloorHere ? FaceYaw + 180.f : FaceYaw;
	return FTransform(FRotator(0.f, FRotator::NormalizeAxis(Yaw), 0.f), FVector(Centre.X, Centre.Y, LowerFloor * HeightStep));
}

float FLevelGeometry::GetFaceYaw(const EHexFace Face)
{
	return 60.f * static_cast<int32>(Face);
}
