// Moves a character by an accepted push (push and stun R2): an additive root motion source whose speed fades evenly to
// nothing, so the character keeps walking or flying on its own meanwhile.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/RootMotionSource.h"
#include "PushMovement.generated.h"

class ACharacter;

USTRUCT()
struct TYPICALSHOOTER_API FRootMotionSource_Push : public FRootMotionSource
{
	GENERATED_BODY()

	FRootMotionSource_Push();

	/** At the start of the push, cm/s. */
	UPROPERTY()
	FVector Velocity = FVector::ZeroVector;

	virtual FRootMotionSource* Clone() const override;
	virtual bool Matches(const FRootMotionSource* Other) const override;
	virtual void PrepareRootMotion(float SimulationTime, float MovementTickTime, const ACharacter& Character,
		const UCharacterMovementComponent& MoveComponent) override;
	virtual bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess) override;
	virtual UScriptStruct* GetScriptStruct() const override;
};

template <>
struct TStructOpsTypeTraits<FRootMotionSource_Push> : public TStructOpsTypeTraitsBase2<FRootMotionSource_Push>
{
	enum
	{
		WithNetSerializer = true,
		WithCopy = true
	};
};

namespace PushMovement
{
	/** Velocity (horizontal) fades to nothing within Duration, of which Elapsed is over already; Lift throws the character up. */
	void Start(ACharacter& Character, const FVector& Velocity, float Lift, float Duration, float Elapsed = 0.f);
}
