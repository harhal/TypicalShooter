// Base anim instance of the locomotion animation blueprints (ABP_Humanoid_Base, FP arms; later other skeletons):
// snapshots the owning character on the game thread and computes FLocomotionAnimState on the animation worker thread.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/LocomotionAnimState.h"
#include "TSLocomotionAnimInstance.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UTSLocomotionAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
	const FLocomotionAnimState& GetLocomotionState() const { return Locomotion; }

	/** Whether a Movement.State.* tag is active (ABP branches for special movement modes). */
	UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
	bool HasMovementState(FGameplayTag State) const { return Locomotion.MovementStates.HasTag(State); }

protected:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	FLocomotionAnimState Locomotion;

	/** Game-thread snapshot of the owner (worker-thread input of the derived instances too). */
	FLocomotionAnimInputs Inputs;
};
