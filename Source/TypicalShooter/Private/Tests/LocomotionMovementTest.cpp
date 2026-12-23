// Locomotion core (Docs/Features/Locomotion.md, iteration 1): movement states as Movement.State.* tags with speed /
// acceleration modifiers on UTSCharacterMovementComponent, the max walk speed attribute, both characters using it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "GameFramework/Character.h"
#include "Movement/MovementAttributeSet.h"
#include "Movement/MovementAttributesComponent.h"
#include "Movement/MovementTags.h"
#include "Movement/TSCharacterMovementComponent.h"
#include "Tests/ShootingTestFixture.h"
#include "TypicalShooterCharacter.h"
#include "Tests/TestEnemies.h"

namespace LocomotionMovementTest
{
	/** A walking movement component outside any world: GetMaxSpeed / GetMaxAcceleration need no owner. */
	UTSCharacterMovementComponent* MakeWalkingMovement()
	{
		UTSCharacterMovementComponent* Movement = NewObject<UTSCharacterMovementComponent>();
		Movement->MaxWalkSpeed = 600.f;
		Movement->MaxAcceleration = 2000.f;
		Movement->MovementMode = MOVE_Walking;
		Movement->StateModifiers = { { MovementTags::Movement_State_Sprinting, { 1.5f, 2.f } } };
		return Movement;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionStateModifiersTest, "TypicalShooter.Locomotion.Movement.StateModifiers", ShootingTest::Flags)
bool FLocomotionStateModifiersTest::RunTest(const FString& Parameters)
{
	UTSCharacterMovementComponent* Movement = LocomotionMovementTest::MakeWalkingMovement();
	const FGameplayTag Sprinting = MovementTags::Movement_State_Sprinting;

	TestEqual(TEXT("No state: base walk speed"), Movement->GetMaxSpeed(), 600.f);
	TestEqual(TEXT("No state: base acceleration"), Movement->GetMaxAcceleration(), 2000.f);

	Movement->SetStateActive(Sprinting, true);
	TestTrue(TEXT("State is active"), Movement->IsStateActive(Sprinting));
	TestTrue(TEXT("Active states list it"), Movement->GetActiveStates().HasTagExact(Sprinting));
	TestEqual(TEXT("Speed multiplier of the active state"), Movement->GetMaxSpeed(), 900.f);
	TestEqual(TEXT("Acceleration multiplier of the active state"), Movement->GetMaxAcceleration(), 4000.f);

	Movement->SetStateActive(Sprinting, false);
	TestFalse(TEXT("State is inactive"), Movement->IsStateActive(Sprinting));
	TestEqual(TEXT("Speed is back to base"), Movement->GetMaxSpeed(), 600.f);

	Movement->StateModifiers.Reset();
	Movement->SetStateActive(Sprinting, true);
	TestEqual(TEXT("A state without modifiers changes nothing"), Movement->GetMaxSpeed(), 600.f);

	TestTrue(TEXT("Sprinting has default modifiers"),
		GetDefault<UTSCharacterMovementComponent>()->StateModifiers.Contains(MovementTags::Movement_State_Sprinting));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionMaxWalkSpeedAttributeTest, "TypicalShooter.Locomotion.Movement.MaxWalkSpeedAttribute", ShootingTest::Flags)
bool FLocomotionMaxWalkSpeedAttributeTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	ACharacter* Character = F.World->SpawnActor<ACharacter>();
	UAbilitySystemComponent* Asc = NewObject<UAbilitySystemComponent>(Character);
	Asc->RegisterComponent();
	Asc->InitAbilityActorInfo(Character, Character);
	Asc->AddSpawnedAttribute(NewObject<UMovementAttributeSet>(Character));
	Character->GetCharacterMovement()->MaxWalkSpeed = 550.f;
	NewObject<UMovementAttributesComponent>(Character)->RegisterComponent();

	TestEqual(TEXT("Max walk speed starts from the movement component"),
		Asc->GetNumericAttribute(UMovementAttributeSet::GetMaxWalkSpeedAttribute()), 550.f);
	Asc->SetNumericAttributeBase(UMovementAttributeSet::GetMaxWalkSpeedAttribute(), 800.f);
	TestEqual(TEXT("The attribute drives MaxWalkSpeed"), Character->GetCharacterMovement()->MaxWalkSpeed, 800.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionOnCharactersTest, "TypicalShooter.Locomotion.Movement.OnCharacters", ShootingTest::Flags)
bool FLocomotionOnCharactersTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Player uses the locomotion movement component"),
		Cast<UTSCharacterMovementComponent>(GetDefault<ATypicalShooterCharacter>()->GetCharacterMovement()) != nullptr);
	TestTrue(TEXT("Enemies use the locomotion movement component"),
		Cast<UTSCharacterMovementComponent>(GetDefault<ATestEnemy>()->GetCharacterMovement()) != nullptr);
	return true;
}

#endif
