#include "LevelGen/Rooms/LevelCoverMagnet.h"

FVector2D FLevelCoverFootprint::GetClosestPoint(const FVector2D& Point) const
{
	const FVector2D Local = (Point - Centre).GetRotated(-Yaw);
	const FVector2D Clamped(FMath::Clamp(Local.X, -HalfExtents.X, HalfExtents.X), FMath::Clamp(Local.Y, -HalfExtents.Y, HalfExtents.Y));
	return Centre + Clamped.GetRotated(Yaw);
}

FVector2D LevelCoverMagnet::GetShift(const FVector2D& Centre, const float Radius, const TArray<FLevelCoverFootprint>& Beside, const float MaxShift)
{
	double Nearest = TNumericLimits<double>::Max();
	FVector2D Target = Centre;
	for (const FLevelCoverFootprint& Footprint : Beside)
	{
		const FVector2D Point = Footprint.GetClosestPoint(Centre);
		const double Distance = FVector2D::Distance(Centre, Point);
		if (Distance < Nearest)
		{
			Nearest = Distance;
			Target = Point;
		}
	}
	const double Gap = Nearest - Radius;
	if (Beside.IsEmpty() || Gap <= 0.0 || Nearest <= UE_KINDA_SMALL_NUMBER)
	{
		return FVector2D::ZeroVector;
	}
	return (Target - Centre) / Nearest * FMath::Min(Gap, static_cast<double>(FMath::Max(0.f, MaxShift)));
}
