#include "Enemies/Types/BufferChairSpring.h"

void FBufferChairSpring::Push(const FVector& Direction, const float Damage, const FBufferChairSpringSettings& Settings)
{
	Speed += FVector2D(Direction.GetSafeNormal()) * Damage * Settings.PushPerDamage;
}

void FBufferChairSpring::Step(const float DeltaSeconds, const FBufferChairSpringSettings& Settings)
{
	FMath::SpringDamper(Tilt, Speed, FVector2D::ZeroVector, FVector2D::ZeroVector, DeltaSeconds, Settings.Frequency, Settings.Damping);
	if (Tilt.SizeSquared() > FMath::Square(Settings.MaxTilt))
	{
		// The end stop: no further, and nothing left of the speed towards it.
		const FVector2D Out = Tilt.GetSafeNormal();
		Tilt = Out * Settings.MaxTilt;
		Speed -= Out * FMath::Max(FVector2D::DotProduct(Speed, Out), 0.0);
	}
	FMath::SpringDamper(Follower, FollowerSpeed, Tilt, FVector2D::ZeroVector, DeltaSeconds, Settings.FollowerFrequency,
		Settings.FollowerDamping);
}

FQuat FBufferChairSpring::ToRotation(const FVector2D& InTilt)
{
	const FVector Axis = FVector::CrossProduct(FVector::UpVector, FVector(InTilt, 0.0));
	return FQuat(Axis.GetSafeNormal(), FMath::DegreesToRadians(InTilt.Size()));
}
