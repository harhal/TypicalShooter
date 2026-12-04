// Base of the first person arms ABP (Docs/Features/Locomotion.md, R13): the locomotion state plus the procedural arms
// pose (bob, sway, sprint pose, aim correction) that the ABP applies to the arm bones.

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

	/** Socket along the barrel of the weapon attached to the arms mesh (X axis = barrel); none = no aim correction. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arms|Aim")
	FName AimSocket = TEXT("Muzzle");

	/** How fast the correction follows the barrel error (1 / s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arms|Aim", meta = (ClampMin = "0.1"))
	float AimCorrectionSpeed = 15.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arms|Aim", meta = (ClampMin = "0"))
	float MaxAimCorrection = 60.f;

	/** Current pitch correction of the arms, degrees (negative lowers the barrel). */
	UPROPERTY(BlueprintReadOnly, Category = "Arms|Aim")
	float AimCorrection = 0.f;

private:
	TOptional<FRotator> LastAim;

	/** Game thread: measures the held weapon and steps AimCorrection. */
	void UpdateAimCorrection(float DeltaSeconds);
	const USceneComponent* FindAimedWeapon();

	TWeakObjectPtr<const USceneComponent> AimedWeapon;
	FQuat AimCorrectionRotation = FQuat::Identity;
};
