// First person aim correction (Docs/Features/Locomotion.md, R13): the copied body pose holds the rifle off the view
// direction, so the arms turn by a correction that follows the measured barrel pitch towards the look pitch.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/FirstPersonAimCorrection.h"
#include "Tests/ShootingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionAimCorrectionStepTest, "TypicalShooter.Locomotion.Arms.AimCorrectionStep", ShootingTest::Flags)
bool FLocomotionAimCorrectionStepTest::RunTest(const FString& Parameters)
{
	// The pose holds the barrel 27 degrees above the look; the correction acts directly on the barrel pitch.
	constexpr float PoseOffset = 27.f;
	constexpr float Look = 10.f;
	float Correction = 0.f;
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		const float Barrel = Look + PoseOffset + Correction;
		Correction = FirstPersonAimCorrection::Step(Correction, Look, Barrel, 1.f / 60.f, 15.f, 60.f);
	}
	TestEqual(TEXT("Converges to cancel the pose offset"), Correction, -PoseOffset, 0.1f);

	TestEqual(TEXT("Clamped to the max correction"),
		FirstPersonAimCorrection::Step(0.f, 0.f, 170.f, 1.f, 15.f, 60.f), -60.f, 0.001f);
	TestEqual(TEXT("Wrapped angles"), FirstPersonAimCorrection::Step(0.f, 0.f, 350.f, 1.f, 15.f, 60.f), 10.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionAimCorrectionSpaceTest, "TypicalShooter.Locomotion.Arms.AimCorrectionSpace", ShootingTest::Flags)
bool FLocomotionAimCorrectionSpaceTest::RunTest(const FString& Parameters)
{
	// The arms mesh is turned -90 yaw from the view (mannequin convention); the correction pitches about the view's
	// right axis, so a direction along the view turns up by the angle and keeps its yaw.
	const FRotator View(20.f, 120.f, 0.f);
	const FQuat Component = FRotator(0.f, 30.f, 0.f).Quaternion();
	const FQuat Delta = FirstPersonAimCorrection::ToComponentSpace(View, Component, 10.f);

	const FVector InComponent = Component.UnrotateVector(View.Vector());
	const FRotator Turned = Component.RotateVector(Delta.RotateVector(InComponent)).Rotation();
	TestEqual(TEXT("Pitched up by the angle"), static_cast<float>(Turned.Pitch), 30.f, 0.01f);
	TestEqual(TEXT("Yaw kept"), static_cast<float>(Turned.Yaw), 120.f, 0.01f);
	return true;
}

#endif
