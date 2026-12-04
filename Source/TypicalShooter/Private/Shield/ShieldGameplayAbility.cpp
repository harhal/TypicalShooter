#include "Shield/ShieldGameplayAbility.h"

#include "AbilitySystemComponent.h"
#include "Movement/MovementTags.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "PowerGrid/SourceAmmoComponent.h"
#include "Shield/ShieldComponent.h"

UShieldGameplayAbility::UShieldGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	CancelAbilitiesWithTag.AddTag(MovementTags::Ability_Movement_Sprint); // locomotion R2: attacking ends a sprint
}

const FShieldParams* UShieldGameplayAbility::FindParams(const UObject* ReceiverItem)
{
	const FPowerReceiverParams* Receiver = FPowerReceiverParams::Find(ReceiverItem);
	return Receiver ? &Receiver->Shield : nullptr;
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
		FShieldSnapshot Snapshot = FShieldSnapshot::Make(*Params, *Asc);
		Snapshot.Curse = FPowerReceiverParams::Find(GetCurrentSourceObject())->Curse;
		Shield->Raise(Snapshot);
		USourceAmmoComponent::ReportUseOf(Avatar, GetCurrentSourceObject());
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
