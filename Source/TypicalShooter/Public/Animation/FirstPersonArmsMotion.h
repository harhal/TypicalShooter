// Procedural motion of the first person arms (Docs/Features/Locomotion.md, R13): walk bob scaled by ground speed,
// sway lagging behind the look, a lowered sprint pose. Pure math, stepped every animation update by the arms anim
// instance; the arms ABP applies Offset / Rotation to the arm bones (the camera hangs on the mesh's head, so the mesh
// itself must not move).

#pragma once

#include "CoreMinimal.h"
#include "Animation/LocomotionAnimState.h"
#include "FirstPersonArmsMotion.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FFirstPersonArmsSettings
{
	GENERATED_BODY()

	/** Ground distance of one full bob cycle (left-right), cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bob", meta = (ClampMin = "1"))
	float BobStride = 1.f;

	/** Bob amplitude at ReferenceSpeed: side (Y) and vertical (Z), cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bob")
	FVector BobAmplitude = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bob", meta = (ClampMin = "1"))
	float ReferenceSpeed = 1.f;

	/** The bob grows with the speed up to this multiple of BobAmplitude. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bob", meta = (ClampMin = "0"))
	float MaxBobScale = 1.f;

	/** How fast the bob amplitude follows the speed (FInterpTo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bob", meta = (ClampMin = "0.1"))
	float BobBlendSpeed = 1.f;

	/** Sway in degrees per degree-per-second of look rotation (opposite to the turn). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway")
	float SwayPerLookRate = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway", meta = (ClampMin = "0"))
	float SwayMax = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway", meta = (ClampMin = "0.1"))
	float SwayBlendSpeed = 1.f;

	/** Pose of the arms while sprinting: weapon lowered and turned in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sprint")
	FVector SprintOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sprint")
	FRotator SprintRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sprint", meta = (ClampMin = "0.1"))
	float SprintBlendSpeed = 1.f;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FFirstPersonArmsPose
{
	GENERATED_BODY()

	/** Arms offset in camera space (X forward, Y right, Z up), cm. */
	UPROPERTY(BlueprintReadOnly, Category = "Arms")
	FVector Offset = FVector::ZeroVector;

	/** Arms rotation in camera space, degrees. */
	UPROPERTY(BlueprintReadOnly, Category = "Arms")
	FRotator Rotation = FRotator::ZeroRotator;

	UPROPERTY(BlueprintReadOnly, Category = "Arms")
	float SprintAlpha = 0.f;

	float BobPhase = 0.f;
	float BobScale = 0.f;
	FRotator Sway = FRotator::ZeroRotator;
};

namespace FirstPersonArmsMotion
{
	/** Advances the arms by DeltaTime: State = the character's locomotion, LookDelta = aim change since the last step. */
	TYPICALSHOOTER_API FFirstPersonArmsPose Step(const FFirstPersonArmsPose& Previous, const FLocomotionAnimState& State,
		const FRotator& LookDelta, float DeltaTime, const FFirstPersonArmsSettings& Settings);
}
