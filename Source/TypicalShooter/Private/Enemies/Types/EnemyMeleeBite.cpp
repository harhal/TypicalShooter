#include "Enemies/Types/EnemyMeleeBite.h"

bool EnemyMeleeBite::CanBite(const FVector& From, const FVector& Forward, const FVector& Target, const float Reach, const float HalfAngleDegrees)
{
	const FVector ToTarget = (Target - From) * FVector(1.f, 1.f, 0.f);
	const float Distance = ToTarget.Size();
	if (Distance > Reach)
	{
		return false;
	}
	if (Distance < 1.f)
	{
		return true; // on top of it: any direction will do
	}
	const FVector Facing = (Forward * FVector(1.f, 1.f, 0.f)).GetSafeNormal();
	return FVector::DotProduct(ToTarget / Distance, Facing) >= FMath::Cos(FMath::DegreesToRadians(HalfAngleDegrees)) - KINDA_SMALL_NUMBER;
}
