// What the locomotion animation blueprints read (Docs/Features/Locomotion.md, R9): computed from the character's
// movement every animation update by UTSLocomotionAnimInstance. Skeleton-agnostic: humanoids, later quadrupeds /
// brutes use the same state. New movement modes show up as tags in MovementStates, not as new fields.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "LocomotionAnimState.generated.h"

class ACharacter;

/** Cardinal movement direction relative to the body: picks the directional animation (orientation warping fills the rest). */
UENUM(BlueprintType)
enum class ELocomotionDirection : uint8
{
	Forward,
	Backward,
	Left,
	Right,
};

/** Game-thread snapshot of the character, input of LocomotionAnimState::Compute. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLocomotionAnimInputs
{
	GENERATED_BODY()

	FVector Velocity = FVector::ZeroVector;
	FRotator ActorRotation = FRotator::ZeroRotator;
	/** Where the character aims (ACharacter::GetBaseAimRotation: control rotation, replicated pitch on others). */
	FRotator AimRotation = FRotator::ZeroRotator;
	bool bOnGround = true;
	bool bHasAcceleration = false;
	FGameplayTagContainer MovementStates;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLocomotionAnimState
{
	GENERATED_BODY()

	/** Horizontal speed on the ground (0 in the air), cm/s. */
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float GroundSpeed = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float VerticalSpeed = 0.f;

	/** Movement direction relative to the body, degrees in (-180, 180]: 0 forward, 90 right. */
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float DirectionAngle = 0.f;

	/** Cardinal direction with hysteresis; kept while standing. */
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	ELocomotionDirection Direction = ELocomotionDirection::Forward;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bIsMoving = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bHasAcceleration = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bOnGround = true;

	/** Aim relative to the body, degrees: pitch up positive, yaw right positive (aim offset input). */
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float AimPitch = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float AimYaw = 0.f;

	/** AimPitch / AimYaw scaled to -1..1 (AimAlphaDegrees = 1, clamped): the axes of the aim offset assets. */
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float AimPitchAlpha = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float AimYawAlpha = 0.f;

	/** Active Movement.State.* tags (sprinting; later crouching, sliding...). */
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	FGameplayTagContainer MovementStates;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLocomotionAnimSettings
{
	GENERATED_BODY()

	/** Below this ground speed the character counts as standing, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Locomotion", meta = (ClampMin = 0))
	float MovingSpeed = 0.f;

	/** Half-width of the band around a direction border in which the previous direction is kept, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Locomotion", meta = (ClampMin = 0))
	float DirectionHysteresis = 0.f;

	/** Aim angle that maps to 1 on an aim offset axis, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Locomotion", meta = (ClampMin = 1))
	float AimAlphaDegrees = 1.f;
};

namespace LocomotionAnimState
{
	TYPICALSHOOTER_API FLocomotionAnimInputs Gather(const ACharacter& Character);
	TYPICALSHOOTER_API FLocomotionAnimState Compute(const FLocomotionAnimInputs& Inputs, const FLocomotionAnimState& Previous,
		const FLocomotionAnimSettings& Settings);
}
