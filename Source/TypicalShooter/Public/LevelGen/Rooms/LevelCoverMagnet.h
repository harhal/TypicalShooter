// A pillar drawn to the cover beside it (TileOccupancy R3b): pure plane geometry of cover footprints.

#pragma once

#include "CoreMinimal.h"

/** A cover piece seen from above: a rectangle turned by Yaw (degrees) around its centre. */
struct TYPICALSHOOTER_API FLevelCoverFootprint
{
	FVector2D Centre = FVector2D::ZeroVector;
	FVector2D HalfExtents = FVector2D::ZeroVector;
	float Yaw = 0.f;

	/** The point of the rectangle nearest to Point (Point itself when inside). */
	FVector2D GetClosestPoint(const FVector2D& Point) const;
};

namespace LevelCoverMagnet
{
	/**
	 * How far a pillar of Radius at Centre moves towards the nearest of Beside: straight at its closest point until the
	 * pillar touches it, at most MaxShift; zero without cover beside or when it already touches.
	 */
	TYPICALSHOOTER_API FVector2D GetShift(const FVector2D& Centre, float Radius, const TArray<FLevelCoverFootprint>& Beside, float MaxShift);
}
