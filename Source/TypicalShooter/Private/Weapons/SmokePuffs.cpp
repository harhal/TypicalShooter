#include "Weapons/SmokePuffs.h"

#include "Weapons/WeaponSmokeSettings.h"

void FSmokePuffs::Step(const float DeltaSeconds, const TOptional<FVector>& Source)
{
	const UWeaponSmokeSettings& Look = *GetDefault<UWeaponSmokeSettings>();
	for (FPuff& Puff : Puffs)
	{
		Puff.Age += DeltaSeconds;
		Puff.Location += Puff.Velocity * DeltaSeconds;
	}
	Puffs.RemoveAll([&Look](const FPuff& Puff) { return Puff.Age >= Look.Lifetime; });

	UntilNext -= DeltaSeconds;
	if (!Source || UntilNext > 0.f)
	{
		return;
	}
	// One a step is enough: a long frame leaves a gap, not a heap.
	UntilNext = Look.Interval;
	FPuff& Puff = Puffs.AddDefaulted_GetRef();
	Puff.Location = *Source;
	Puff.Velocity = FVector::UpVector * Look.RiseSpeed + FMath::VRand() * FMath::FRand() * Look.DriftSpeed;
	Puff.Rotation = FQuat(FVector::UpVector, FMath::FRand() * UE_TWO_PI);
}

TArray<FTransform> FSmokePuffs::GetTransforms(const float MeshSize) const
{
	const UWeaponSmokeSettings& Look = *GetDefault<UWeaponSmokeSettings>();
	TArray<FTransform> Transforms;
	for (const FPuff& Puff : Puffs)
	{
		const float Scale = MeshSize > 0.f ? Look.Size / MeshSize * FMath::Sin(Puff.Age / Look.Lifetime * UE_PI) : 0.f;
		Transforms.Emplace(Puff.Rotation, Puff.Location, FVector(Scale));
	}
	return Transforms;
}
