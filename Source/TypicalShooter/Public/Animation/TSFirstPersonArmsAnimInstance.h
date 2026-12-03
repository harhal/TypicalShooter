// Base of the first person arms ABP (Docs/Features/Locomotion.md, R13): the locomotion state plus the procedural arms
// pose (bob, sway, sprint pose) that the ABP applies to the arm bones.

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
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arms")
	FFirstPersonArmsSettings ArmsSettings;

	UPROPERTY(BlueprintReadOnly, Category = "Arms")
	FFirstPersonArmsPose ArmsPose;

private:
	TOptional<FRotator> LastAim;
};
