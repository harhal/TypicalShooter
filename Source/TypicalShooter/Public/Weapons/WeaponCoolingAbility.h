// Active cooling of the weapon in hand (ItemUpgrades R20); another weapon in hand ends it.

#pragma once

#include "CoreMinimal.h"
#include "ItemAbilities/SlotCoolingAbility.h"
#include "WeaponCoolingAbility.generated.h"

class UActiveWeaponComponent;

UCLASS()
class TYPICALSHOOTER_API UWeaponCoolingAbility : public USlotCoolingAbility
{
	GENERATED_BODY()

public:
	UWeaponCoolingAbility();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	virtual int32 FindSlot(const AActor& Avatar) const override;

private:
	TWeakObjectPtr<UActiveWeaponComponent> Weapons;
	FDelegateHandle WeaponChangedHandle;
};
