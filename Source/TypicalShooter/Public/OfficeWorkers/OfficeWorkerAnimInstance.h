// What the body of an office worker tells its animation blueprint on every machine (OfficeWorkers R15, R17): how fast somebody moves them.
// Nobody says so, it is seen from where they stand, so it does not matter who moves them; whether they are led by the collar the worker
// knows. The blueprint picks the clip.

#pragma once

#include "Animation/AnimInstance.h"
#include "OfficeWorkerAnimInstance.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UOfficeWorkerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	bool IsWalking() const { return bWalking; }
	bool IsLed() const { return bLed; }

protected:
	/** Over the floor, cm/s. */
	UPROPERTY(BlueprintReadOnly, Category = "Office Worker")
	float Speed = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Office Worker")
	bool bWalking = false;

	/** Somebody leads them by the collar. */
	UPROPERTY(BlueprintReadOnly, Category = "Office Worker")
	bool bLed = false;

	/** Of the walk clip: Speed by the speed it was made for. */
	UPROPERTY(BlueprintReadOnly, Category = "Office Worker")
	float WalkRate = 1.f;

	/** Walks from this speed on. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Office Worker", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float WalkSpeed = 0.f;

	/** The speed at which the feet of the walk clip do not slide. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Office Worker", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float ClipSpeed = 0.f;

	/** The same of the clip of one who is led. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Office Worker", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float LedClipSpeed = 0.f;

	/** A change of place shows in Speed this fast: places come over the network in jumps. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Office Worker", meta = (ClampMin = "0"))
	float SpeedSmoothing = 0.f;

private:
	FVector LastPlace = FVector::ZeroVector;
	bool bPlaced = false;
};
