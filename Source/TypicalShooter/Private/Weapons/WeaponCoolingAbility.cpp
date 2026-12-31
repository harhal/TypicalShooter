#include "Weapons/WeaponCoolingAbility.h"

#include "Carry/CarryTags.h"
#include "Weapons/ActiveWeaponComponent.h"

UWeaponCoolingAbility::UWeaponCoolingAbility()
{
	ActivationBlockedTags.AddTag(CarryTags::State_HandsFull); // the weapon is put away (NeoPlasma R5)
}

int32 UWeaponCoolingAbility::FindSlot(const AActor& Avatar) const
{
	const UActiveWeaponComponent* AvatarWeapons = Avatar.FindComponentByClass<UActiveWeaponComponent>();
	return AvatarWeapons ? AvatarWeapons->GetActiveSlot() : INDEX_NONE;
}

void UWeaponCoolingAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Weapons = ActorInfo->AvatarActor->FindComponentByClass<UActiveWeaponComponent>();
	WeaponChangedHandle = Weapons->GetChangedDelegate().AddUObject(this, &ThisClass::Finish);
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UWeaponCoolingAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled)
{
	if (UActiveWeaponComponent* WeaponsPtr = Weapons.Get())
	{
		WeaponsPtr->GetChangedDelegate().Remove(WeaponChangedHandle);
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
