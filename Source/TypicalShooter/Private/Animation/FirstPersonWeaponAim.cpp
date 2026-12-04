#include "Animation/FirstPersonWeaponAim.h"

FVector FirstPersonWeaponAim::AimTarget(const FVector& ViewLocation, const FVector& ViewDirection, const FVector& AimPoint,
	const float MinDistance)
{
	return FVector::DistSquared(ViewLocation, AimPoint) >= FMath::Square(MinDistance)
		? AimPoint
		: ViewLocation + ViewDirection.GetSafeNormal() * MinDistance;
}

FQuat FirstPersonWeaponAim::HandRotation(const FVector& BarrelOrigin, const FVector& Target, const FVector& Up,
	const FQuat& BarrelInHand)
{
	const FQuat Barrel = FRotationMatrix::MakeFromXZ(Target - BarrelOrigin, Up).ToQuat();
	return Barrel * BarrelInHand.Inverse();
}
