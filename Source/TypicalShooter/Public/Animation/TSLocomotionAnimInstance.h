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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion")
	FLocomotionAnimSettings LocomotionSettings;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	FLocomotionAnimState Locomotion;

	/** Game-thread snapshot of the owner (worker-thread input of the derived instances too). */
	FLocomotionAnimInputs Inputs;

	/** Left hand grip socket of the weapon attached to this mesh; none = no left hand IK. */
	UPROPERTY(EditDefaultsOnly, Category = "Locomotion|Weapon Grip")
	FName WeaponLeftGripSocket;

	/** This mesh's socket at the left palm (mirror of the socket the weapon hangs on). */
	UPROPERTY(EditDefaultsOnly, Category = "Locomotion|Weapon Grip")
	FName LeftPalmSocket;

	UPROPERTY(EditDefaultsOnly, Category = "Locomotion|Weapon Grip")
	FName GripRightHandBone;

	UPROPERTY(EditDefaultsOnly, Category = "Locomotion|Weapon Grip")
	FName GripLeftHandBone;

	/** Curve of the clips that take the left hand off the weapon: 1 = it follows the clip (Locomotion R11). */
	UPROPERTY(EditDefaultsOnly, Category = "Locomotion|Weapon Grip")
	FName LeftHandReleaseCurve;

	/** Left hand IK effector in the right hand's bone space (Two Bone IK on hand_l, Bone Space, target = hand_r). */
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion|Weapon Grip")
	FVector LeftHandGripEffector = FVector::ZeroVector;

	/** Weight of the left hand grip IK: 1 while the mesh holds a weapon with WeaponLeftGripSocket and no clip takes the hand off. */
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion|Weapon Grip")
	float LeftHandGripAlpha = 0.f;

private:
	/** From the last evaluated pose: where the left hand bone goes so the palm is on the weapon's grip. */
	bool UpdateLeftHandGrip();
	/** 1 = on the weapon, 0 = let go by the animation played. */
	float GetLeftHandHold() const;

	TWeakObjectPtr<const USceneComponent> GripWeapon;
};
