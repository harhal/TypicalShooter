// Character movement of the player and the enemies (Docs/Features/Locomotion.md, "Ядро и точки расширения").
// Movement states (sprinting now; crouching, sliding... later) are Movement.State.* tags: while a state is active its
// entry in StateModifiers scales the max speed and acceleration. A new state = a new tag + a table entry.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayTagContainer.h"
#include "TSCharacterMovementComponent.generated.h"

/** How an active movement state changes the movement. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FMovementStateModifiers
{
	GENERATED_BODY()

	/** Multiplies the max speed of the current movement mode. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement State", meta = (ClampMin = "0"))
	float SpeedMultiplier = 1.f;

	/** Multiplies the max acceleration. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement State", meta = (ClampMin = "0"))
	float AccelerationMultiplier = 1.f;
};

UCLASS(ClassGroup = (Movement), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UTSCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UTSCharacterMovementComponent();

	/** Modifiers per movement state; a state without an entry changes nothing. Several active states multiply. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement States", meta = (Categories = "Movement.State"))
	TMap<FGameplayTag, FMovementStateModifiers> StateModifiers;

	/** Turns a movement state on / off (abilities do it; prediction of a state is added with its iteration). */
	void SetStateActive(FGameplayTag State, bool bActive);

	UFUNCTION(BlueprintPure, Category = "Movement States")
	bool IsStateActive(FGameplayTag State) const { return ActiveStates.HasTagExact(State); }

	const FGameplayTagContainer& GetActiveStates() const { return ActiveStates; }

	virtual float GetMaxSpeed() const override;
	virtual float GetMaxAcceleration() const override;

private:
	/** Product of the modifiers of all active states. */
	FMovementStateModifiers CombineActiveModifiers() const;

	FGameplayTagContainer ActiveStates;
};
