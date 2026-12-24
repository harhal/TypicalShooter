// First person camera effects of movement states (Docs/Features/Locomotion.md, R7, iteration 7a): while a state is
// active its effect shifts the camera (sprint: wider field of view), blended in and out; effects can be turned off.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Movement/CameraStateEffectsComponent.h"
#include "Tests/LocomotionTestFixture.h"
#include "Tests/StartingItemsTestContent.h"
#include "TypicalShooterCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionCameraTargetTest, "TypicalShooter.Locomotion.Camera.TargetFieldOfView", ShootingTest::Flags)
bool FLocomotionCameraTargetTest::RunTest(const FString& Parameters)
{
	const FGameplayTag Sprinting = MovementTags::Movement_State_Sprinting;
	const TMap<FGameplayTag, FCameraStateEffect> Effects = { { Sprinting, { 8.f } } };

	TestEqual(TEXT("No state: base"), UCameraStateEffectsComponent::TargetFieldOfView(90.f, Effects, FGameplayTagContainer(), true), 90.f);
	TestEqual(TEXT("Sprint widens"), UCameraStateEffectsComponent::TargetFieldOfView(90.f, Effects, FGameplayTagContainer(Sprinting), true), 98.f);
	TestEqual(TEXT("Disabled effects keep the base"),
		UCameraStateEffectsComponent::TargetFieldOfView(90.f, Effects, FGameplayTagContainer(Sprinting), false), 90.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionCameraSprintTest, "TypicalShooter.Locomotion.Camera.SprintFieldOfView", ShootingTest::Flags)
bool FLocomotionCameraSprintTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const LocomotionTest::FRunner R(F);
	UCameraComponent* Camera = NewObject<UCameraComponent>(R.Character);
	Camera->SetFieldOfView(90.f);
	Camera->RegisterComponent();
	UCameraStateEffectsComponent* Effects = NewObject<UCameraStateEffectsComponent>(R.Character);
	Effects->StateEffects = { { MovementTags::Movement_State_Sprinting, { 8.f } } };
	Effects->BlendSpeed = 8.f;
	Effects->RegisterComponent();

	R.Movement()->SetStateRequested(MovementTags::Movement_State_Sprinting, true);
	R.Run(0.f, 0.05f);
	const float Early = Camera->FieldOfView;
	TestTrue(FString::Printf(TEXT("Blends in, no jump (%.1f)"), Early), Early > 90.f && Early < 97.f);
	R.Run(0.f, 1.f);
	TestEqual(TEXT("Sprint field of view"), Camera->FieldOfView, 98.f, 0.2f);

	R.Movement()->SetStateRequested(MovementTags::Movement_State_Sprinting, false);
	R.Run(0.f, 1.f);
	TestEqual(TEXT("Back to the base field of view"), Camera->FieldOfView, 90.f, 0.2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionCameraOnPlayerTest, "TypicalShooter.Locomotion.Camera.OnPlayer", ShootingTest::Flags)
bool FLocomotionCameraOnPlayerTest::RunTest(const FString& Parameters)
{
	const UClass* Class = LoadClass<ATypicalShooterCharacter>(nullptr, StartingItemsTest::CharacterPath);
	const ATypicalShooterCharacter* Player = Class ? Class->GetDefaultObject<ATypicalShooterCharacter>() : nullptr;
	if (!TestNotNull(TEXT("Player blueprint"), Player))
	{
		return false;
	}
	const FGameplayTag Sprinting = MovementTags::Movement_State_Sprinting;
	const UCameraStateEffectsComponent* Effects = Player->FindComponentByClass<UCameraStateEffectsComponent>();
	if (TestNotNull(TEXT("Player has camera state effects"), Effects))
	{
		TestTrue(TEXT("Sprint has a camera effect"), Effects->StateEffects.Contains(Sprinting) && Effects->BlendSpeed > 0.f);
	}
	const UTSCharacterMovementComponent* Movement = Cast<UTSCharacterMovementComponent>(Player->GetCharacterMovement());
	if (TestNotNull(TEXT("Player has the movement with states"), Movement))
	{
		TestTrue(TEXT("Sprint changes the speed"), Movement->StateModifiers.Contains(Sprinting) && Movement->SprintMaxInputAngle > 0.f);
	}
	return true;
}

#endif
