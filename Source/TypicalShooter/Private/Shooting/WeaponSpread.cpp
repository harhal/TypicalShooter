#include "Shooting/WeaponSpread.h"

float FWeaponSpread::Get(const double Now, const float RecoveryPerSecond) const
{
	const double Elapsed = FMath::Max(Now - Time, 0.0);
	return FMath::Max(Degrees - static_cast<float>(Elapsed * RecoveryPerSecond), 0.f);
}

void FWeaponSpread::AddShot(const double Now, const float RecoveryPerSecond, const float PerShot, const float Max)
{
	Degrees = FMath::Min(Get(Now, RecoveryPerSecond) + PerShot, Max);
	Time = Now;
}

FVector FWeaponSpread::Deviate(const FVector& Direction, const float Degrees)
{
	return Degrees > 0.f ? FMath::VRandCone(Direction, FMath::DegreesToRadians(Degrees)) : Direction;
}
