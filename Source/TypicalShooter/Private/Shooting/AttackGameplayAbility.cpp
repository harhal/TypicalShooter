#include "Shooting/AttackGameplayAbility.h"

#include "AbilitySystemComponent.h"
#include "Animation/CharacterActionAnimComponent.h"
#include "Animation/CharacterActionTags.h"
#include "Carry/CarryTags.h"
#include "Movement/MovementTags.h"
#include "Engine/World.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerSourceCharge.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "Shooting/ShotAim.h"
#include "Shooting/ShotProjectile.h"
#include "Shooting/WeaponKickComponent.h"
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
	ActivationBlockedTags.AddTag(CarryTags::State_HandsFull);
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
	NextShotTime = GetWorld()->GetTimeSeconds();
	StartBurst();
}

void UAttackGameplayAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	ShotsLeftInBurst = 0;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UAttackGameplayAbility::StartBurst()
{
	ShotsLeftInBurst = WeaponStats::Read(*GetAbilitySystemComponentFromActorInfo(), Slot).ShotsPerBurst;
	FireNextShot();
}

void UAttackGameplayAbility::FireNextShot()
{
	const FAttackStats Stats = WeaponStats::Read(*GetAbilitySystemComponentFromActorInfo(), Slot);
	// Shots are scheduled from the previous one's due time, not from the frame its timer fired in, so the fire rate does
	// not depend on the frame rate. At most one frame of lateness is carried over: a hitch gives no volley.
	const UWorld& World = *GetWorld();
	const double Now = World.GetTimeSeconds();
	NextShotTime = FMath::Max(NextShotTime, Now - World.GetDeltaSeconds());
	// Shots with no interval, and shots already due, go out in the same frame.
	while (ShotsLeftInBurst > 0)
	{
		if (!HasRounds())
		{
			Finish(); // the magazine is empty: it reloads by itself (power sources R10)
			return;
		}
		FireShot();
		if (!IsActive())
		{
			return; // the last round of an unpowered receiver: its ability was taken away (power sources R9)
		}
		--ShotsLeftInBurst;
		if (ShotsLeftInBurst > 0 && Stats.ShotInterval > 0.f)
		{
			NextShotTime += Stats.ShotInterval;
			if (NextShotTime > Now)
			{
				SetTimer(NextShotTime - Now, &UAttackGameplayAbility::FireNextShot);
				return;
			}
		}
	}
	NextShotTime += Stats.BurstInterval;
	SetTimer(NextShotTime - Now, &UAttackGameplayAbility::OnBurstIntervalElapsed);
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
	KickAim(Stats);
	PlayFireAction();
	// Last: spending the last round of an unpowered receiver takes the ability away.
	PowerSourceCharge::SpendReceiverCharge(GetCurrentSourceObject(), 1);
}

void UAttackGameplayAbility::PlayFireAction() const
{
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	if (UCharacterActionAnimComponent* Actions = Avatar ? Avatar->FindComponentByClass<UCharacterActionAnimComponent>() : nullptr)
	{
		Actions->PlayAction(CharacterActionTags::Action_Fire);
	}
}

void UAttackGameplayAbility::KickAim(const FAttackStats& Stats) const
{
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	if (UWeaponKickComponent* Kick = Avatar ? Avatar->FindComponentByClass<UWeaponKickComponent>() : nullptr)
	{
		Kick->Kick(Stats.RecoilPitch, Stats.RecoilYaw);
	}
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
	AActor* Avatar = GetAvatarActorFromActorInfo();
	const FShotAim Aim = FShotAim::Compute(*Avatar, Stats.FireEndDistance);
	const FVector AimDirection = FWeaponSpread::Deviate(
		ShotMath::AimDirection(Aim.Muzzle, Aim.AimPoint, Aim.ViewDirection), SpreadDegrees);

	FProjectileShotParams Params;
	Params.Damage = Stats.Damage;
	Params.Damage.Instigator = Avatar;
	Params.Speed = Stats.ProjectileSpeed;
	Params.GravityScale = Stats.GravityScale;
	Params.MaxTravelDistance = Stats.FireEndDistance - Stats.FireStartDistance;
	Params.DamageLossPerHit = Stats.DamageLoss;
	if (const FPowerReceiverParams* Receiver = FPowerReceiverParams::Find(GetCurrentSourceObject()))
	{
		Params.Curse = Receiver->Curse; // R21, R22
	}

	APawn* Instigator = Cast<APawn>(Avatar);
	const UAbilitySystemComponent& Asc = *GetAbilitySystemComponentFromActorInfo();
	const float CritChance = CharacterStats::Get(Asc, ECharacterStat::CritChance);
	const float CritDamage = CharacterStats::Get(Asc, ECharacterStat::CritDamage);
	for (const FVector& Direction : ShotMath::ProjectileDirections(AimDirection, Pattern, Stats.PatternScale))
	{
		// Every projectile rolls its own crit (receiver abilities R10).
		FProjectileShotParams ProjectileParams = Params;
		const float Crit = CharacterStats::RollCritMultiplier(CritChance, CritDamage, FMath::FRand());
		ProjectileParams.Damage.Scale(Crit);
		ProjectileParams.bCrit = Crit > 1.f;
		AShotProjectile::SpawnShot(Avatar->GetWorld(), ProjectileClass,
			ShotMath::SpawnTransform(Aim.Muzzle, Direction, Stats.FireStartDistance), ProjectileParams, Avatar, Instigator);
	}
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
