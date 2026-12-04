// First person weapon aim (Docs/Features/Locomotion.md, R13): the right hand turns so the held weapon's barrel points
// at the aim point; aim points closer than a minimum distance are pushed out along the view.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/FirstPersonWeaponAim.h"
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

#endif
