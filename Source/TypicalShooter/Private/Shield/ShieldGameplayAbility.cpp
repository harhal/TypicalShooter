#include "Shield/ShieldGameplayAbility.h"

#include "AbilitySystemComponent.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "PowerGrid/SourceAmmoComponent.h"
#include "Shield/ShieldComponent.h"

UShieldGameplayAbility::UShieldGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
}

const FShieldParams* UShieldGameplayAbility::FindParams(const UObject* ReceiverItem)
{
	const UInventoryItem* Item = Cast<UInventoryItem>(ReceiverItem);
	const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
	const FPowerGrid_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FPowerGrid_ItemFragment>() : nullptr;
	return Fragment ? &Fragment->Receiver.Shield : nullptr;
}

bool UShieldGameplayAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	const UShieldComponent* Shield = Avatar ? Avatar->FindComponentByClass<UShieldComponent>() : nullptr;
	const UReceiverCooldownsComponent* Cooldowns = Avatar ? Avatar->FindComponentByClass<UReceiverCooldownsComponent>() : nullptr;
	// A second press while the shield is up does nothing (R17).
	return Shield && !Shield->IsUp() && (!Cooldowns || Cooldowns->IsReady(EReceiverSlot::Shield))
		&& Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UShieldGameplayAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	AActor* Avatar = GetAvatarActorFromActorInfo();
	UShieldComponent* Shield = Avatar ? Avatar->FindComponentByClass<UShieldComponent>() : nullptr;
	const FShieldParams* Params = FindParams(GetCurrentSourceObject());
	const UAbilitySystemComponent* Asc = GetAbilitySystemComponentFromActorInfo();
	if (HasAuthority(&ActivationInfo) && Shield && Params && Asc)
	{
		Shield->Raise(FShieldSnapshot::Make(*Params, *Asc));
		USourceAmmoComponent::ReportUseOf(Avatar, GetCurrentSourceObject());
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
