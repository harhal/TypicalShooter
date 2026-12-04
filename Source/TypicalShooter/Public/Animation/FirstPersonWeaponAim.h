// First person weapon aim (Docs/Features/Locomotion.md, R13): the arms copy the body pose, which holds the weapon off
// the view. The arms ABP turns the right hand so the held weapon's barrel points at the current aim point (the shot's
// view trace) and pulls the left hand after it with two bone IK. Pure math.

#pragma once

#include "CoreMinimal.h"

class UCameraComponent;
class USceneComponent;

namespace FirstPersonWeaponAim
{
	/** The weapon attached to Arms that has BarrelSocket, if any. */
	TYPICALSHOOTER_API const USceneComponent* FindHeldWeapon(const USceneComponent& Arms, FName BarrelSocket);

	/** World point that is on screen where the first person primitive point MuzzleSocket is drawn: first person
	 * primitives are rendered with Camera's first person field of view (and scale). The scale is ignored, so a full size
	 * projectile spawned there looks right (FMinimalViewInfo::TransformWorldToFirstPerson). View = Camera's location +
	 * ViewRotation. */
	TYPICALSHOOTER_API FVector OnScreenMuzzle(const UCameraComponent& Camera, const FRotator& ViewRotation,
		const FVector& MuzzleSocket);

	/** Where the barrel aims: AimPoint, or the point MinDistance along the view when AimPoint is closer than that
	 * (keeps the weapon from turning sharply at a wall in front of the camera). */
	TYPICALSHOOTER_API FVector AimTarget(const FVector& ViewLocation, const FVector& ViewDirection, const FVector& AimPoint,
		float MinDistance);

	/** World rotation of the hand that points the barrel (X axis of the barrel frame) from BarrelOrigin at Target, the
	 * barrel's Z axis as close to Up as possible. BarrelInHand = rotation of the barrel frame relative to the hand. */
	TYPICALSHOOTER_API FQuat HandRotation(const FVector& BarrelOrigin, const FVector& Target, const FVector& Up,
		const FQuat& BarrelInHand);
}
