#include "UI/PowerGrid/PowerGridTrace.h"

namespace PowerGridTraceDetail
{
	FVector2D Snap(const FVector2D& Point)
	{
		return FVector2D(FMath::RoundToDouble(Point.X), FMath::RoundToDouble(Point.Y));
	}
}

TArray<FVector2D> PowerGridTrace::Route(const FVector2D& FromCenter, const FVector2D& ToCenter)
{
	using PowerGridTraceDetail::Snap;
	const FVector2D Start = Snap(FMath::Lerp(FromCenter, ToCenter, StartFraction));
	const FVector2D End = Snap(FMath::Lerp(FromCenter, ToCenter, EndFraction));
	const FVector2D Delta = End - Start;
	const double Diagonal = FMath::Min(FMath::Abs(Delta.X), FMath::Abs(Delta.Y));
	if (Diagonal == 0.0 || FMath::Abs(Delta.X) == FMath::Abs(Delta.Y))
	{
		return { Start, End };
	}
	const FVector2D Bend = Start + FVector2D(FMath::Sign(Delta.X) * Diagonal, FMath::Sign(Delta.Y) * Diagonal);
	return { Start, Bend, End };
}

TArray<FVector2D> PowerGridTrace::RouteBeside(const FVector2D& FromCenter, const FVector2D& ToCenter)
{
	const FVector2D Along = ToCenter - FromCenter;
	// Screen Y points down: (-Y, X) is to the right going From -> To.
	const FVector2D Side = FVector2D(-Along.Y, Along.X) * SideFraction;
	return Route(FromCenter + Side, ToCenter + Side);
}
