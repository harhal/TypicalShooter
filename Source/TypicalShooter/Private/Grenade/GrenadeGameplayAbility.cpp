#include "Grenade/GrenadeGameplayAbility.h"

#include "AbilitySystemComponent.h"
#include "Movement/MovementTags.h"
#include "Engine/World.h"
#include "Grenade/GrenadeProjectile.h"
#include "Grenade/GrenadeStats.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "PowerGrid/SourceAmmoComponent.h"
#include "Shooting/ShotAim.h"
#include "Stats/CharacterStats.h"
#include "TimerManager.h"

namespace GrenadeAbilityPrivate
{
	UReceiverCooldownsComponent* FindCooldowns(const AActor* Avatar)
	{
		return Avatar ? Avatar->FindComponentByClass<UReceiverCooldownsComponent>() : nullptr;
	}
}

UGrenadeGameplayAbility::UGrenadeGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	GrenadeClass = AGrenadeProjectile::StaticClass();
	CancelAbilitiesWithTag.AddTag(MovementTags::Ability_Movement_Sprint); // locomotion R2: attacking ends a sprint
}

const FGrenadeParams* UGrenadeGameplayAbility::FindParams(const UObject* ReceiverItem)
{
	const FPowerReceiverParams* Receiver = FPowerReceiverParams::Find(ReceiverItem);
	return Receiver ? &Receiver->Grenade : nullptr;
}

bool UGrenadeGameplayAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const UReceiverCooldownsComponent* Cooldowns = GrenadeAbilityPrivate::FindCooldowns(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr);
	return (!Cooldowns || Cooldowns->IsReady(EReceiverSlot::Grenade))
		&& Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UGrenadeGameplayAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	const FGrenadeParams* Params = FindParams(GetCurrentSourceObject());
	if (!HasAuthority(&ActivationInfo) || !Params || !GetAbilitySystemComponentFromActorInfo() || !GetAvatarActorFromActorInfo())
	{
		Finish();
		return;
	}
	// The cooldown counts from the end of the series (R16); started now, it survives losing the ability mid-series.
	if (UReceiverCooldownsComponent* Cooldowns = GrenadeAbilityPrivate::FindCooldowns(GetAvatarActorFromActorInfo()))
	{
		const float Bonus = CharacterStats::Get(*GetAbilitySystemComponentFromActorInfo(), ECharacterStat::GrenadeCooldown);
		Cooldowns->StartCooldown(EReceiverSlot::Grenade, Params->GetSeriesDuration() + CharacterStats::Cooldown(Params->Cooldown, Bonus));
	}
	ThrowsLeft = FMath::Max(Params->ThrowsPerSeries, 1);
	ThrowNext();
}

void UGrenadeGameplayAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	ThrowsLeft = 0;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UGrenadeGameplayAbility::ThrowNext()
{
	const FGrenadeParams* Params = FindParams(GetCurrentSourceObject());
	if (!Params)
	{
		Finish();
		return;
	}
	ThrowOnce(*Params);
	if (!IsActive())
	{
		return; // the throw emptied the sources: the receiver lost power and its ability was taken away
	}
	if (--ThrowsLeft > 0)
	{
		GetWorld()->GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateUObject(this, &ThisClass::ThrowNext),
			FMath::Max(Params->ThrowInterval, KINDA_SMALL_NUMBER), false);
		return;
	}
	Finish();
}

void UGrenadeGameplayAbility::ThrowOnce(const FGrenadeParams& Params)
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	const UAbilitySystemComponent& Asc = *GetAbilitySystemComponentFromActorInfo();
	const FShotAim Aim = FShotAim::Compute(*Avatar, 2000.f);
	const FVector AimDirection = ShotMath::AimDirection(Aim.Muzzle, Aim.AimPoint, Aim.ViewDirection);
	const FPowerReceiverParams* Receiver = FPowerReceiverParams::Find(GetCurrentSourceObject());
	for (const FVector& Direction : ShotMath::ProjectileDirections(AimDirection, Params.Pattern, 1.f))
	{
		// Each grenade remembers its own snapshot with its own crit roll and the receiver's curse (R10, R14).
		FGrenadeSnapshot Snapshot = GrenadeStats::MakeSnapshot(Params, Asc, FMath::FRand());
		Snapshot.Curse = Receiver ? Receiver->Curse : TInstancedStruct<FReceiverCurse>();
		AGrenadeProjectile::Throw(Avatar->GetWorld(), Aim.Muzzle + Direction * SpawnDistance,
			Direction * Params.ThrowSpeed + Avatar->GetVelocity(), Snapshot, Avatar, GrenadeClass);
	}
	// One throw = one use, whatever the grenade count (R4).
	USourceAmmoComponent::ReportUseOf(Avatar, GetCurrentSourceObject());
}

void UGrenadeGameplayAbility::Finish()
{
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}
