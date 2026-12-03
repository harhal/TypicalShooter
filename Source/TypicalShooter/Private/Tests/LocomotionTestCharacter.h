// Bare character with the locomotion movement component, for automation tests (no ASC, no gameplay components).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Movement/TSCharacterMovementComponent.h"
#include "LocomotionTestCharacter.generated.h"

UCLASS(NotBlueprintable, HideDropdown, Transient)
class ALocomotionTestCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	explicit ALocomotionTestCharacter(const FObjectInitializer& ObjectInitializer)
		: Super(ObjectInitializer.SetDefaultSubobjectClass<UTSCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
	{
	}

	UTSCharacterMovementComponent* GetTSMovement() const { return Cast<UTSCharacterMovementComponent>(GetCharacterMovement()); }
};
