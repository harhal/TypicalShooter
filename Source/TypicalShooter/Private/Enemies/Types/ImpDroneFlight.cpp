#include "Enemies/Types/ImpDroneFlight.h"

FVector ImpDroneFlight::DesiredPoint(const FInput& In, const FImpDroneFlightSettings& Settings)
{
	FVector Away = (In.Position - In.Target) * FVector(1.f, 1.f, 0.f);
	Away = Away.IsNearlyZero() ? FVector::ForwardVector : Away.GetSafeNormal();
	const FVector Side = FVector::CrossProduct(FVector::UpVector, Away);
	const float SideSwing = FMath::Sin(UE_TWO_PI * In.Time / Settings.SidePeriod + In.Phase);
	const float HeightSwing = FMath::Sin(UE_TWO_PI * In.Time / Settings.HeightPeriod + 2.f * In.Phase);

	FVector Point = In.Target + Away * Settings.HoverDistance + Side * Settings.SideAmplitude * SideSwing;
	const float Mid = 0.5f * (Settings.MinHeight + Settings.MaxHeight);
	const float Half = 0.5f * FMath::Max(Settings.MaxHeight - Settings.MinHeight, 0.f);
	Point.Z = In.FloorZ + Mid + Half * HeightSwing;
	return Point;
}

FVector ImpDroneFlight::DesiredVelocity(const FInput& In, const FImpDroneFlightSettings& Settings)
{
	return ((DesiredPoint(In, Settings) - In.Position) * Settings.ApproachGain).GetClampedToMaxSize(Settings.Speed);
}

FVector ImpDroneFlight::Avoid(const FVector& Desired, const FVector& WallNormal, const float SideHint,
	const FImpDroneFlightSettings& Settings)
{
	const FVector Normal = WallNormal.GetSafeNormal();
	const float Speed = Desired.Size();
	if (Speed <= UE_KINDA_SMALL_NUMBER || FVector::DotProduct(Desired, Normal) >= 0.f)
	{
		return Desired; // not into the wall
	}
	FVector Along = FVector::VectorPlaneProject(Desired, Normal);
	if (Along.Size() < Settings.HeadOnShare * Speed)
	{
		// Head-on: the hint picks a side along the wall (horizontal, so it goes around rather than up the wall).
		FVector Side = FVector::CrossProduct(Normal, FVector::UpVector);
		Side = Side.IsNearlyZero() ? FVector::RightVector : Side.GetSafeNormal();
		Along = Side * (SideHint < 0.f ? -1.f : 1.f);
	}
	return Along.GetSafeNormal() * Speed + Normal * Settings.PushShare * Speed;
}

FVector ImpDroneFlight::Step(const FVector& Velocity, const FVector& Desired, const float Acceleration, const float DeltaTime)
{
	return Velocity + (Desired - Velocity).GetClampedToMaxSize(Acceleration * DeltaTime);
}
