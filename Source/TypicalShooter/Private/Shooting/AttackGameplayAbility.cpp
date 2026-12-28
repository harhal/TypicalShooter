#include "Shooting/AttackGameplayAbility.h"

#include "AbilitySystemComponent.h"
#include "Movement/MovementTags.h"
#include "Engine/World.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerSourceCharge.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "Shooting/ShotProjectile.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotVolley.h"
#include "Shooting/WeaponStats.h"
#include "Stats/CharacterStats.h"
#include "Misc/DataValidation.h"
#include "TimerManager.h"

UAttackGameplayAbility::UAttackGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	bReplicateInputDirectly = true; // the server checks the held button to repeat bursts
	CancelAbilitiesWithTag.AddTag(MovementTags::Ability_Movement_Sprint); // locomotion R2: attacking ends a sprint
}

bool UAttackGameplayAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	// The weapon slot cooling down (a reload, a hacker's debuff) holds the primary attack.
	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	const UReceiverCooldownsComponent* Cooldowns = Avatar ? Avatar->FindComponentByClass<UReceiverCooldownsComponent>() : nullptr;
	if (Slot == EAttackSlot::Primary && Cooldowns && !Cooldowns->IsReady(EReceiverSlot::Weapon))
	{
		return false;
	}
	return HasRounds(PowerSourceCharge::FindSpecSourceObject(Handle, ActorInfo))
		&& Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UAttackGameplayAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (!HasAuthority(&ActivationInfo) || !GetAbilitySystemComponentFromActorInfo() || !GetAvatarActorFromActorInfo())
	{
		Finish();
		return;
	}
	Burst.Begin(GetWorld()->GetTimeSeconds());
	StartBurst();
}

void UAttackGameplayAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Burst.Stop();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UAttackGameplayAbility::StartBurst()
{
	Burst.StartBurst(WeaponStats::Read(*GetAbilitySystemComponentFromActorInfo(), Slot).ShotsPerBurst);
	FireNextShot();
}

void UAttackGameplayAbility::FireNextShot()
{
	const FAttackStats Stats = WeaponStats::Read(*GetAbilitySystemComponentFromActorInfo(), Slot);
	const UWorld& World = *GetWorld();
	const TOptional<float> Delay = Burst.FireDue(World.GetTimeSeconds(), World.GetDeltaSeconds(), Stats.ShotInterval, Stats.BurstInterval, [this]
	{
		if (!HasRounds())
		{
			return false; // the magazine is empty: it reloads by itself (power sources R10)
		}
		FireShot();
		return IsActive(); // the last round of an unpowered receiver: its ability was taken away (power sources R9)
	});
	if (Delay.IsSet())
	{
		SetTimer(Delay.GetValue(), Burst.IsBurstOver() ? &UAttackGameplayAbility::OnBurstIntervalElapsed : &UAttackGameplayAbility::FireNextShot);
	}
	else if (IsActive())
	{
		Finish();
	}
}

void UAttackGameplayAbility::OnBurstIntervalElapsed()
{
	const FGameplayAbilitySpec* Spec = GetCurrentAbilitySpec();
	if (Spec && Spec->InputPressed)
	{
		StartBurst();
	}
	else
	{
		Finish();
	}
}

void UAttackGameplayAbility::FireShot()
{
	const FAttackStats Stats = WeaponStats::Read(*GetAbilitySystemComponentFromActorInfo(), Slot);
	// The shot uses the spread reached so far, then grows it and kicks the aim (R12).
	const double Now = GetWorld()->GetTimeSeconds();
	SpawnProjectiles(Stats, Spread.Get(Now, Stats.SpreadRecovery));
	Spread.AddShot(Now, Stats.SpreadRecovery, Stats.SpreadPerShot, Stats.SpreadMax);
	ShotVolley::PlayRecoil(*GetAvatarActorFromActorInfo(), Stats);
	// Last: spending the last round of an unpowered receiver takes the ability away.
	PowerSourceCharge::SpendReceiverCharge(GetCurrentSourceObject(), 1);
}

bool UAttackGameplayAbility::HasRounds() const
{
	return HasRounds(GetCurrentSourceObject());
}

bool UAttackGameplayAbility::HasRounds(const UObject* SourceObject)
{
	// The receiver item granting this ability is the spec's source object; its stored charge is the magazine.
	return !Cast<UInventoryItem>(SourceObject) || PowerSourceCharge::IsReceiverCharged(SourceObject);
}

void UAttackGameplayAbility::SpawnProjectiles(const FAttackStats& Stats, const float SpreadDegrees) const
{
	const UAbilitySystemComponent& Asc = *GetAbilitySystemComponentFromActorInfo();
	FShotVolley Volley;
	Volley.Stats = Stats;
	if (Stats.DamageLoss < 1.f)
	{
		Volley.Stats.Damage.Tags.AddTag(ShootingTags::Damage_Trait_Piercing); // the attributes say it with the loss alone
	}
	Volley.Pattern = Pattern;
	Volley.ProjectileClass = ProjectileClass;
	Volley.CritChance = CharacterStats::Get(Asc, ECharacterStat::CritChance);
	Volley.CritDamage = CharacterStats::Get(Asc, ECharacterStat::CritDamage);
	Volley.SpreadDegrees = SpreadDegrees;
	if (const FPowerReceiverParams* Receiver = FPowerReceiverParams::Find(GetCurrentSourceObject()))
	{
		Volley.Curse = Receiver->Curse; // R21, R22
	}
	ShotVolley::Fire(*GetAvatarActorFromActorInfo(), Volley);
}

void UAttackGameplayAbility::Finish()
{
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}

void UAttackGameplayAbility::SetTimer(const float Delay, void (UAttackGameplayAbility::*Callback)())
{
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	if (Delay <= 0.f)
	{
		// Never loop within a frame (zero burst interval + held input would fire endlessly in one frame).
		Timer = Timers.SetTimerForNextTick(FTimerDelegate::CreateUObject(this, Callback));
		return;
	}
	Timers.SetTimer(Timer, FTimerDelegate::CreateUObject(this, Callback), Delay, false);
}

#if WITH_EDITOR
EDataValidationResult UAttackGameplayAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (!ProjectileClass)
	{
		Context.AddError(INVTEXT("Nothing is shot: Projectile Class."));
	}
	if (Pattern.Offsets.IsEmpty())
	{
		Context.AddError(INVTEXT("A shot has no projectiles: Pattern."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
