// First person weapon aim (Docs/Features/Locomotion.md, R13): the right hand turns so the held weapon's barrel points
// at the aim point; aim points closer than a minimum distance are pushed out along the view.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/FirstPersonWeaponAim.h"
#include "Animation/WeaponGripIK.h"
#include "Camera/CameraComponent.h"
#include "Tests/ShootingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionWeaponAimTargetTest, "TypicalShooter.Locomotion.Arms.WeaponAimTarget", ShootingTest::Flags)
bool FLocomotionWeaponAimTargetTest::RunTest(const FString& Parameters)
{
	const FVector View(0.f, 0.f, 100.f);
	const FVector Far(5000.f, 0.f, 100.f);
	TestEqual(TEXT("A far aim point is kept"), FirstPersonWeaponAim::AimTarget(View, FVector::ForwardVector, Far, 100.f), Far);
	TestEqual(TEXT("A close aim point is pushed out along the view"),
		FirstPersonWeaponAim::AimTarget(View, FVector::ForwardVector, FVector(30.f, 5.f, 100.f), 100.f), FVector(100.f, 0.f, 100.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionWeaponAimHandTest, "TypicalShooter.Locomotion.Arms.WeaponAimHand", ShootingTest::Flags)
bool FLocomotionWeaponAimHandTest::RunTest(const FString& Parameters)
{
	// Barrel frame in the hand as on the template rifle: weapon yawed 90 from the hand, barrel along the weapon's +Y.
	const FQuat BarrelInHand = FRotator(10.f, 180.f, 0.f).Quaternion();
	const FVector Origin(10.f, 20.f, 30.f);
	const FVector Target(800.f, -300.f, 500.f);
	const FQuat Hand = FirstPersonWeaponAim::HandRotation(Origin, Target, FVector::UpVector, BarrelInHand);

	const FQuat Barrel = Hand * BarrelInHand;
	const FVector Wanted = (Target - Origin).GetSafeNormal();
	TestTrue(TEXT("Barrel points at the target"), Barrel.GetAxisX().Equals(Wanted, 1.e-4f));
	TestTrue(TEXT("Barrel stays upright (no roll)"), FMath::IsNearlyZero(Barrel.GetAxisY().Z, 1.e-4f));
	TestTrue(TEXT("Barrel top faces up"), Barrel.GetAxisZ().Z > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionWeaponAimMuzzleOnScreenTest, "TypicalShooter.Locomotion.Arms.MuzzleOnScreen", ShootingTest::Flags)
bool FLocomotionWeaponAimMuzzleOnScreenTest::RunTest(const FString& Parameters)
{
	// First person primitives are drawn with their own field of view and scale: the shot starts where the muzzle is seen.
	UCameraComponent* Camera = NewObject<UCameraComponent>();
	Camera->SetFieldOfView(90.f);
	Camera->SetEnableFirstPersonFieldOfView(true);
	Camera->SetFirstPersonFieldOfView(70.f);
	Camera->SetEnableFirstPersonScale(true);
	Camera->SetFirstPersonScale(0.6f);
	Camera->SetWorldLocation(FVector(0.f, 0.f, 100.f));

	const FVector Socket(60.f, 15.f, 88.f);
	const FVector Muzzle = FirstPersonWeaponAim::OnScreenMuzzle(*Camera, FRotator::ZeroRotator, Socket);
	const FVector Local = Muzzle - Camera->GetComponentLocation();
	const FVector SocketLocal = Socket - Camera->GetComponentLocation();
	// Screen offset = lateral / depth / tan(half FOV): the scene FOV for the world point, the first person FOV for the muzzle.
	const double Tan = FMath::Tan(FMath::DegreesToRadians(45.f));
	const double FirstPersonTan = FMath::Tan(FMath::DegreesToRadians(35.f));
	TestEqual(TEXT("Same depth (the first person scale is ignored)"), Local.X, SocketLocal.X, 0.01);
	TestEqual(TEXT("Same horizontal screen offset"), Local.Y / Local.X / Tan, SocketLocal.Y / SocketLocal.X / FirstPersonTan, 1.e-4);
	TestEqual(TEXT("Same vertical screen offset"), Local.Z / Local.X / Tan, SocketLocal.Z / SocketLocal.X / FirstPersonTan, 1.e-4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionWeaponGripEffectorTest, "TypicalShooter.Locomotion.Body.LeftHandEffector", ShootingTest::Flags)
bool FLocomotionWeaponGripEffectorTest::RunTest(const FString& Parameters)
{
	// Left hand at (10, 0, 0) turned 90 degrees: its palm offset (5, 0, 0) points along world Y.
	const FTransform LeftHand(FRotator(0.f, 90.f, 0.f), FVector(10.f, 0.f, 0.f));
	const FVector Grip(20.f, 5.f, 0.f);
	TestEqual(TEXT("The hand goes where its palm lands on the grip (right hand at the origin)"),
		WeaponGripIK::LeftHandEffector(FTransform::Identity, LeftHand, FVector(5.f, 0.f, 0.f), Grip), FVector(20.f, 0.f, 0.f));
	const FTransform RightHand(FRotator(0.f, 90.f, 0.f), FVector(0.f, 0.f, 10.f));
	TestEqual(TEXT("... expressed in the right hand's space"),
		WeaponGripIK::LeftHandEffector(RightHand, LeftHand, FVector(5.f, 0.f, 0.f), Grip), FVector(0.f, -20.f, -10.f));
	return true;
}
#endif
