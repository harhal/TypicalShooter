// Dodge (ItemUpgrades R24): a short dash along the ground plane where the character is going, straight ahead if it stands. The item
// working in the dodge slot, the built-in one included, says how far; each dash heats the slot, and a jammed slot has to cool down.
// Local predicted: the owning client dashes at once and tells the server the direction.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "DodgeGameplayAbility.generated.h"

class ACharacter;

UCLASS(Abstract, Blueprintable)
class TYPICALSHOOTER_API UDodgeGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UDodgeGameplayAbility();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	/** Of every dodge: a longer one takes more time. */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0", ForceUnits = "cm/s"))
	float Speed = 0.f;

private:
	/** Where the controlling machine wants to go. */
	static FVector FindDirection(const ACharacter& Character);
	/** The owning client tells the server the direction; the server waits for it. */
	void SendDirection(const FVector& Direction) const;
	void WaitForDirection();
	void HandleDirection(const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ApplicationTag);

	void Dash(const FVector& Direction);
	UFUNCTION()
	void HandleFinished();

	FDelegateHandle DirectionHandle;
};
