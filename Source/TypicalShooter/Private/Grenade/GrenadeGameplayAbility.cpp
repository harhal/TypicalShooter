#include "Grenade/GrenadeGameplayAbility.h"

#include "AbilitySystemComponent.h"
#include "Movement/MovementTags.h"
#include "Engine/World.h"
#include "Grenade/GrenadeProjectile.h"
#include "Grenade/GrenadeStats.h"
#include "Shooting/ShootingTags.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "PowerGrid/PowerSourceCharge.h"
#include "Shooting/ShotAim.h"
#include "Stats/CharacterStats.h"
#include "Misc/DataValidation.h"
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
	// A series needs the receiver's stored charge (power sources R11).
	return (!Cooldowns || Cooldowns->IsReady(EReceiverSlot::Grenade))
		&& PowerSourceCharge::IsReceiverCharged(PowerSourceCharge::FindSpecSourceObject(Handle, ActorInfo))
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
	// The whole series is one use of the stored charge, spent when it ends: unpowered, the receiver keeps its ability
	// only while charged (power sources R9, R11).
	bSeriesStarted = true;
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
	const bool bSpend = bSeriesStarted;
	bSeriesStarted = false;
	const UObject* Receiver = GetCurrentSourceObject();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	// After ending: spending may take the ability away (unpowered receiver).
	if (bSpend)
	{
		PowerSourceCharge::SpendReceiverCharge(Receiver, 1);
	}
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
		return; // the ability was taken away mid-series (the receiver left its slot)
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
	const FShotAim Aim = FShotAim::Compute(*Avatar, AimRange);
	const FVector AimDirection = ShotMath::AimDirection(Aim.Muzzle, Aim.AimPoint, Aim.ViewDirection);
	const FPowerReceiverParams* Receiver = FPowerReceiverParams::Find(GetCurrentSourceObject());
	for (const FVector& Direction : ShotMath::ProjectileDirections(AimDirection, Params.Pattern, 1.f))
	{
		// Each grenade remembers its own snapshot with its own crit roll and the receiver's curse (R10, R14).
		FGrenadeSnapshot Snapshot = GrenadeStats::MakeSnapshot(Params, Asc, FMath::FRand());
		Snapshot.Damage.Tags.AddTag(ShootingTags::Damage_Trait_HurtsShooter); // receivers have no tags of their own (ItemUpgrades)
		Snapshot.Curse = Receiver ? Receiver->Curse : TInstancedStruct<FReceiverCurse>();
		AGrenadeProjectile::Throw(Avatar->GetWorld(), Aim.Muzzle + Direction * SpawnDistance,
			Direction * Params.ThrowSpeed + Avatar->GetVelocity(), Snapshot, Avatar, GrenadeClass);
	}
}

void UGrenadeGameplayAbility::Finish()
{
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}

#if WITH_EDITOR
EDataValidationResult UGrenadeGameplayAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (!GrenadeClass)
	{
		Context.AddError(INVTEXT("Nothing is thrown: Grenade Class."));
	}
	if (AimRange <= 0.f)
	{
		Context.AddError(INVTEXT("The throw does not aim: Aim Range."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
