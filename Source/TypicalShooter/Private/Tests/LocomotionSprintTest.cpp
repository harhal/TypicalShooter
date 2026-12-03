// Sprint, movement side (Docs/Features/Locomotion.md, iteration 2a): requested movement states become active only
// when their conditions hold (sprint: on the ground, input within the forward cone), and predicted states travel in
// the saved move's compressed flags.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "Movement/MovementStateFlags.h"
#include "Movement/MovementTags.h"
#include "Tests/LocomotionTestCharacter.h"
#include "Tests/ShootingTestFixture.h"

namespace LocomotionSprintTest
{
	/** AI-controlled test character standing on a large floor, facing +X. */
	struct FRunner
	{
		const ShootingTest::FWorldFixture& F;
		ALocomotionTestCharacter* Character = nullptr;

		explicit FRunner(const ShootingTest::FWorldFixture& InF) : F(InF)
		{
			AActor* Floor = F.World->SpawnActor<AActor>();
			UBoxComponent* Box = NewObject<UBoxComponent>(Floor);
			Box->SetBoxExtent(FVector(20000.f, 20000.f, 10.f));
			Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Floor->SetRootComponent(Box);
			Box->RegisterComponent();
			Box->SetWorldLocation(FVector(0.f, 0.f, -10.f));

			Character = F.World->SpawnActor<ALocomotionTestCharacter>(FVector(0.f, 0.f, 120.f), FRotator::ZeroRotator);
			Character->SpawnDefaultController();
			Movement()->MaxWalkSpeed = 600.f;
			F.Tick(0.5f);
		}

		UTSCharacterMovementComponent* Movement() const { return Character->GetTSMovement(); }
		bool IsSprinting() const { return Movement()->IsStateActive(MovementTags::Movement_State_Sprinting); }

		/** Moves with input at YawDegrees from the character's forward for Seconds. */
		void Run(const float YawDegrees, const float Seconds) const
		{
			const FVector Direction = FRotator(0.f, YawDegrees, 0.f).Vector();
			for (float Elapsed = 0.f; Elapsed < Seconds; Elapsed += 1.f / 60.f)
			{
				Character->AddMovementInput(Direction, 1.f);
				F.Tick(1.f / 60.f);
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionSprintConditionsTest, "TypicalShooter.Locomotion.Sprint.Conditions", ShootingTest::Flags)
bool FLocomotionSprintConditionsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const LocomotionSprintTest::FRunner R(F);
	if (!TestTrue(TEXT("Character stands on the floor"), R.Movement()->IsMovingOnGround()))
	{
		return false;
	}

	R.Run(0.f, 0.5f);
	TestFalse(TEXT("No sprint without a request"), R.IsSprinting());

	R.Movement()->SetStateRequested(MovementTags::Movement_State_Sprinting, true);
	R.Run(0.f, 1.f);
	TestTrue(TEXT("Requested sprint is active when running forward"), R.IsSprinting());
	TestTrue(FString::Printf(TEXT("Runs faster than walking (%.0f)"), R.Movement()->Velocity.Size2D()),
		R.Movement()->Velocity.Size2D() > 800.f);

	R.Run(30.f, 0.2f);
	TestTrue(TEXT("Still sprinting with input 30 degrees off forward"), R.IsSprinting());
	R.Run(90.f, 0.2f);
	TestFalse(TEXT("No sprint sideways"), R.IsSprinting());
	R.Run(180.f, 0.2f);
	TestFalse(TEXT("No sprint backwards"), R.IsSprinting());

	R.Run(0.f, 0.2f);
	TestTrue(TEXT("Sprint resumes forward while requested"), R.IsSprinting());
	R.Run(0.f, 0.f);
	F.Tick(0.5f);
	TestFalse(TEXT("No sprint while standing"), R.IsSprinting());

	R.Run(0.f, 0.2f);
	R.Movement()->SetStateRequested(MovementTags::Movement_State_Sprinting, false);
	R.Run(0.f, 0.1f);
	TestFalse(TEXT("Request off ends the sprint"), R.IsSprinting());

	R.Movement()->SetStateRequested(MovementTags::Movement_State_Sprinting, true);
	R.Character->LaunchCharacter(FVector(0.f, 0.f, 600.f), false, true);
	R.Run(0.f, 0.1f);
	TestTrue(TEXT("Character is in the air"), R.Movement()->IsFalling());
	TestFalse(TEXT("No sprint in the air"), R.IsSprinting());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionStateFlagsTest, "TypicalShooter.Locomotion.Sprint.PredictionFlags", ShootingTest::Flags)
bool FLocomotionStateFlagsTest::RunTest(const FString& Parameters)
{
	const FGameplayTag Sprinting = MovementTags::Movement_State_Sprinting;
	TestEqual(TEXT("No states: no flags"), MovementStateFlags::ToFlags(FGameplayTagContainer()), static_cast<uint8>(0));
	const uint8 Flags = MovementStateFlags::ToFlags(FGameplayTagContainer(Sprinting));
	TestEqual(TEXT("Sprint uses the first custom flag"), Flags, static_cast<uint8>(FSavedMove_Character::FLAG_Custom_0));

	FGameplayTagContainer States;
	MovementStateFlags::ApplyFlags(Flags | FSavedMove_Character::FLAG_JumpPressed, States);
	TestTrue(TEXT("Flags restore the sprint request"), States.HasTagExact(Sprinting));
	TestEqual(TEXT("Engine flags add no states"), States.Num(), 1);

	MovementStateFlags::ApplyFlags(FSavedMove_Character::FLAG_JumpPressed, States);
	TestFalse(TEXT("A cleared flag removes the request"), States.HasTagExact(Sprinting));

	const FGameplayTag Unpredicted = MovementTags::Movement_State;
	States.AddTag(Unpredicted);
	MovementStateFlags::ApplyFlags(0, States);
	TestTrue(TEXT("States without a flag are left alone"), States.HasTagExact(Unpredicted));
	return true;
}

#endif
