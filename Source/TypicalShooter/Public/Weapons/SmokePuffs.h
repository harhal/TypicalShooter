// Puffs of smoke that leave a point one after another, rise and shrink away. Pure state, the numbers are UWeaponSmokeSettings.

#pragma once

#include "CoreMinimal.h"

class TYPICALSHOOTER_API FSmokePuffs
{
public:
	/** Moves the puffs on by DeltaSeconds; new ones leave Source, none if it is unset. */
	void Step(float DeltaSeconds, const TOptional<FVector>& Source);

	int32 Num() const { return Puffs.Num(); }
	/** World transforms; a scale of 1 = a mesh as big as MeshSize. */
	TArray<FTransform> GetTransforms(float MeshSize) const;

private:
	struct FPuff
	{
		FVector Location = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		FQuat Rotation = FQuat::Identity;
		float Age = 0.f;
	};

	TArray<FPuff> Puffs;
	float UntilNext = 0.f;
};
