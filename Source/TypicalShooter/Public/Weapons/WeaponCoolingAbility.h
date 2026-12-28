// Active cooling (ItemUpgrades R20): while the button is held, the slot of the weapon in hand cools faster and the character plays
// the cooling. Ends with the button, another weapon in hand or the heat gone. How fast is the character's number, not the weapon's.

#pragma once

#include "Abilities/GameplayAbility.h"
#include "CoreMinimal.h"
#include "WeaponCoolingAbility.generated.h"

class UActiveWeaponComponent;
class UWeaponHeatComponent;

UCLASS()
class TYPICALSHOOTER_API UWeaponCoolingAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UWeaponCoolingAbility();

	/** Heat lost per second on top of the weapon's own cooling. */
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

private:
	/** The slot is cold at another moment now: a shot, an upgrade, another rate. */
	void WaitForCold();
	void Finish();

	TWeakObjectPtr<UWeaponHeatComponent> Heat;
	TWeakObjectPtr<UActiveWeaponComponent> Weapons;
	FDelegateHandle HeatChangedHandle;
	FDelegateHandle WeaponChangedHandle;
	FTimerHandle ColdTimer;
};
