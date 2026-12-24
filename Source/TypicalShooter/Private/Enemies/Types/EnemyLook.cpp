#include "Enemies/Types/EnemyLook.h"

bool FEnemyLookPart::Contains(const FVector& Point, const float Margin) const
{
	const FVector Local = Rotation.UnrotateVector(Point - Location).GetAbs();
	const FVector Half = 0.5f * Size + FVector(Margin);
	return Local.X <= Half.X && Local.Y <= Half.Y && Local.Z <= Half.Z;
}

namespace EnemyLooks
{
	float Hue(const FLinearColor& Color)
	{
		return Color.LinearRGBToHSV().R;
	}

	float HueDistance(const float A, const float B)
	{
		return FMath::Abs(FMath::FindDeltaAngleDegrees(A, B));
	}
}
