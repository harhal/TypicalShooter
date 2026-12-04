#include "Animation/FirstPersonWeaponAim.h"

#include "Camera/CameraComponent.h"

const USceneComponent* FirstPersonWeaponAim::FindHeldWeapon(const USceneComponent& Arms, const FName BarrelSocket)
{
	if (BarrelSocket.IsNone())
	{
		return nullptr;
	}
	for (const USceneComponent* Child : Arms.GetAttachChildren())
	{
		if (Child && Child->DoesSocketExist(BarrelSocket))
		{
			return Child;
		}
	}
	return nullptr;
}

FVector FirstPersonWeaponAim::OnScreenMuzzle(const UCameraComponent& Camera, const FRotator& ViewRotation,
	const FVector& MuzzleSocket)
{
	FMinimalViewInfo View;
	View.Location = Camera.GetComponentLocation();
	View.Rotation = ViewRotation;
	View.FOV = Camera.FieldOfView;
	View.FirstPersonFOV = Camera.bEnableFirstPersonFieldOfView ? Camera.FirstPersonFieldOfView : Camera.FieldOfView;
	View.FirstPersonScale = Camera.bEnableFirstPersonScale ? Camera.FirstPersonScale : 1.f;
	return View.TransformWorldToFirstPerson(MuzzleSocket, true);
}

FVector FirstPersonWeaponAim::AimTarget(const FVector& ViewLocation, const FVector& ViewDirection, const FVector& AimPoint,
	const float MinDistance)
{
	return FVector::DistSquared(ViewLocation, AimPoint) >= FMath::Square(MinDistance)
		? AimPoint
		: ViewLocation + ViewDirection.GetSafeNormal() * MinDistance;
}

FQuat FirstPersonWeaponAim::HandRotation(const FVector& BarrelOrigin, const FVector& Target, const FVector& Up,
	const FQuat& BarrelInHand)
{
	const FQuat Barrel = FRotationMatrix::MakeFromXZ(Target - BarrelOrigin, Up).ToQuat();
	return Barrel * BarrelInHand.Inverse();
}
