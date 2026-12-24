// Shared fixture for locomotion tests: the bare test character on a large floor in a ticking game world (no PIE).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Components/BoxComponent.h"
#include "Movement/MovementTags.h"
#include "Tests/LocomotionTestCharacter.h"
#include "Tests/ShootingTestFixture.h"

namespace LocomotionTest
{
	/** AI-controlled test character standing on a large floor, facing +X. */
	struct FRunner
	{
		const ShootingTest::FWorldFixture& F;
		ALocomotionTestCharacter* Character = nullptr;
		UAbilitySystemComponent* Asc = nullptr;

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
			Movement()->StateModifiers = { { MovementTags::Movement_State_Sprinting, { 1.5f, 1.f } } };
			Movement()->SprintMaxInputAngle = 45.f;
			F.Tick(0.5f);
		}

		/** Adds an ability system with the character as owner and avatar. */
		UAbilitySystemComponent* AddAbilitySystem()
		{
			Asc = NewObject<UAbilitySystemComponent>(Character);
			Asc->RegisterComponent();
			Asc->InitAbilityActorInfo(Character, Character);
			return Asc;
		}

		UTSCharacterMovementComponent* Movement() const { return Character->GetTSMovement(); }
		bool IsSprinting() const { return Movement()->IsStateActive(MovementTags::Movement_State_Sprinting); }
		bool IsSprintRequested() const { return Movement()->GetRequestedStates().HasTagExact(MovementTags::Movement_State_Sprinting); }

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

#endif
