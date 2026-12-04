// Base of the first person arms ABP (Docs/Features/Locomotion.md, R13): the locomotion state plus the procedural arms
// pose (bob, sway, sprint pose) that the ABP applies to the arm bones, and the weapon aim: the right hand turned so the
// held weapon's barrel points at the aim point, the left hand pulled after it by two bone IK.

#pragma once

#include "CoreMinimal.h"
#include "Animation/FirstPersonArmsMotion.h"
#include "Animation/TSLocomotionAnimInstance.h"
#include "TSFirstPersonArmsAnimInstance.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UTSFirstPersonArmsAnimInstance : public UTSLocomotionAnimInstance
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Arms", meta = (BlueprintThreadSafe))
	const FFirstPersonArmsPose& GetArmsPose() const { return ArmsPose; }

protected:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arms")
	FFirstPersonArmsSettings ArmsSettings;

	UPROPERTY(BlueprintReadOnly, Category = "Arms")
	FFirstPersonArmsPose ArmsPose;

	/** Socket along the barrel of the weapon attached to the arms mesh (X axis = barrel); none = no weapon aim. */
	UPROPERTY(EditDefaultsOnly, Category = "Arms|Weapon Aim")
	FName BarrelSocket = TEXT("Muzzle");

	UPROPERTY(EditDefaultsOnly, Category = "Arms|Weapon Aim")
	FName RightHandBone = TEXT("hand_r");

	UPROPERTY(EditDefaultsOnly, Category = "Arms|Weapon Aim")
	FName LeftHandBone = TEXT("hand_l");

	/** Length of the aim trace from the view, cm. */
	UPROPERTY(EditDefaultsOnly, Category = "Arms|Weapon Aim", meta = (ClampMin = "1"))
	float AimRange = 10000.f;

	/** Aim points closer than this are pushed out along the view, cm. */
	UPROPERTY(EditDefaultsOnly, Category = "Arms|Weapon Aim", meta = (ClampMin = "0"))
	float MinAimDistance = 150.f;

	/** Right hand rotation in component space (Transform (Modify) Bone, Replace, Component Space). */
	UPROPERTY(BlueprintReadOnly, Category = "Arms|Weapon Aim")
	FRotator RightHandAimRotation = FRotator::ZeroRotator;

	/** Left hand rotation in component space, keeping its grip relative to the right hand. */
	UPROPERTY(BlueprintReadOnly, Category = "Arms|Weapon Aim")
	FRotator LeftHandAimRotation = FRotator::ZeroRotator;

	/** Left hand IK effector in the right hand's bone space (Two Bone IK, Bone Space, target = right hand). */
	UPROPERTY(BlueprintReadOnly, Category = "Arms|Weapon Aim")
	FVector LeftHandInRightHand = FVector::ZeroVector;

	/** Weight of the weapon aim nodes: 0 without a weapon or a local player, fades out while sprinting. */
	UPROPERTY(BlueprintReadOnly, Category = "Arms|Weapon Aim")
	float WeaponAimAlpha = 0.f;

private:
	bool UpdateWeaponAim();
	const USceneComponent* FindHeldWeapon();

	TOptional<FRotator> LastAim;
	TWeakObjectPtr<const USceneComponent> HeldWeapon;
	FQuat AimHandRotation = FQuat::Identity;
	FQuat LeftInRightRotation = FQuat::Identity;
	bool bWeaponAim = false;
};
