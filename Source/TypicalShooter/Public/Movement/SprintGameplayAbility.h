// Sprint (Docs/Features/Locomotion.md, R2): while active, requests Movement.State.Sprinting from
// UTSCharacterMovementComponent, which turns it on only on the ground with forward input. Local predicted; held
// button = active. Tagged Ability.Movement.Sprint so that attacks cancel it (CancelAbilitiesWithTag).

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "SprintGameplayAbility.generated.h"

class UTSCharacterMovementComponent;

UCLASS()
class TYPICALSHOOTER_API USprintGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	USprintGameplayAbility();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	/** Releasing the button ends the sprint. */
	virtual void InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	static UTSCharacterMovementComponent* GetMovement(const FGameplayAbilityActorInfo* ActorInfo);
};
