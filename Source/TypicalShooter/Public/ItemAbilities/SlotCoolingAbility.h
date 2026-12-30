// Active cooling (ItemUpgrades R20): while the button is held, one slot cools faster and the character plays the cooling. Ends with
// the button, the heat gone, another slot cooled instead or nothing left in the slot. How fast is the character's number, not the
// item's. A child class says which slot.

#pragma once

#include "Abilities/GameplayAbility.h"
#include "CoreMinimal.h"
#include "SlotCoolingAbility.generated.h"

class USlotHeatComponent;

UCLASS(Abstract)
class TYPICALSHOOTER_API USlotCoolingAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	USlotCoolingAbility();

	/** Heat lost per second on top of the item's own cooling. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cooling", meta = (ClampMin = "0"))
	float ActiveCooling = 0.f;

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	/** The slot the button cools now; INDEX_NONE if there is nothing to cool. */
	virtual int32 FindSlot(const AActor& Avatar) const { return INDEX_NONE; }

	void Finish();

private:
	/** The slot is cold at another moment now: a shot, an upgrade, another rate. */
	void HandleHeatChanged();

	/** The one being cooled. */
	int32 Slot = INDEX_NONE;
	TWeakObjectPtr<USlotHeatComponent> Heat;
	FDelegateHandle HeatChangedHandle;
	FTimerHandle ColdTimer;
};
