#include "ItemAbilities/ItemAttackAbility.h"

#include "AbilitySystemComponent.h"
#include "Carry/CarryTags.h"
#include "Engine/World.h"
#include "ItemAbilities/ItemAttackStats.h"
#include "ItemAbilities/ItemCurse.h"
#include "ItemAbilities/ItemProjectile.h"
#include "ItemAbilities/ItemTrigger.h"
#include "ItemBuild/ItemBuildSolver.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Misc/DataValidation.h"
#include "Movement/MovementTags.h"
#include "Shooting/ShotAim.h"
#include "Shooting/ShotEvent.h"
#include "Shooting/ShotProjectile.h"
#include "Shooting/ShotVolley.h"
#include "TimerManager.h"

UItemAttackAbility::UItemAttackAbility()
{
	bReplicateInputDirectly = true; // the server checks the held button to repeat bursts
	ActivationBlockedTags.AddTag(CarryTags::State_HandsFull); // NeoPlasma R5
	CancelAbilitiesWithTag.AddTag(MovementTags::Ability_Movement_Sprint); // locomotion R2: attacking ends a sprint
}

bool UItemAttackAbility::CanFire() const
{
	const FItemBuildValues* Values = GetBuildValues();
	return Values && ItemAttackStats::HasRequiredPower(*Values) && !IsJammed() && !IsCoolingSomething();
}

bool UItemAttackAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	// A client asks the class default object before it sends the press; the one that knows its item is the instance.
	const UAbilitySystemComponent* Asc = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	const FGameplayAbilitySpec* Spec = Asc ? Asc->FindAbilitySpecFromHandle(Handle) : nullptr;
	const UItemAttackAbility* Instance = Spec ? Cast<UItemAttackAbility>(Spec->GetPrimaryInstance()) : nullptr;
	return Instance && Instance->CanFire() && Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UItemAttackAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	Burst.Begin(GetWorld()->GetTimeSeconds());
	StartBurst();
}

void UItemAttackAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Burst.Stop();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UItemAttackAbility::StartBurst()
{
	const FItemBuildValues* Values = GetBuildValues();
	if (!Values)
	{
		Finish();
		return;
	}
	Burst.StartBurst(ItemAttackStats::Resolve(*Values).ShotsPerBurst);
	FireNextShot();
}

void UItemAttackAbility::FireNextShot()
{
	const FItemBuildValues* Values = GetBuildValues();
	const FAttackStats Stats = Values ? ItemAttackStats::Resolve(*Values) : FAttackStats();
	const UWorld& World = *GetWorld();
	const TOptional<float> Delay = Burst.FireDue(World.GetTimeSeconds(), World.GetDeltaSeconds(), Stats.ShotInterval, Stats.BurstInterval, [this]
	{
		if (!CanFire())
		{
			return false; // jammed or being cooled, or the item was taken out of its slot
		}
		FireShot();
		return IsActive();
	});
	if (Delay.IsSet())
	{
		SetTimer(Delay.GetValue(), Burst.IsBurstOver() ? &UItemAttackAbility::OnBurstIntervalElapsed : &UItemAttackAbility::FireNextShot);
	}
	else if (IsActive())
	{
		Finish();
	}
}

void UItemAttackAbility::OnBurstIntervalElapsed()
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

FShotVolley UItemAttackAbility::MakeVolley(const FItemBuildValues& Values) const
{
	FShotVolley Volley;
	Volley.Stats = ItemAttackStats::Resolve(Values);
	Volley.Pattern = Pattern;
	const FItemProjectile* Replacement = Values.FindReplacement<FItemProjectile>();
	Volley.ProjectileClass = Replacement && Replacement->ProjectileClass ? Replacement->ProjectileClass : ProjectileClass;
	Volley.Push = ItemAttackStats::ResolvePush(Values);
	Volley.Explosion = ItemAttackStats::ResolveExplosion(Values, Explosion);
	Volley.FuseTime = Values.Get(ItemBuildTags::Item_Property_FuseTime);
	if (const FItemCurse* Curse = Values.FindReplacement<FItemCurse>())
	{
		Volley.Curse = Curse->Curse;
	}
	Volley.CritChance = Values.Get(ItemBuildTags::Item_Property_CritChance);
	Volley.CritDamage = Values.Get(ItemBuildTags::Item_Property_CritDamage);
	return Volley;
}

void UItemAttackAbility::FireShot()
{
	const FItemBuildValues& Values = *GetBuildValues();
	AActor& Shooter = *GetAvatarActorFromActorInfo();
	const double Now = GetWorld()->GetTimeSeconds();
	const float Heat = Values.Get(ItemBuildTags::Item_Property_HeatPerShot);
	FShotVolley Volley = MakeVolley(Values);
	// The shot uses the spread reached so far, then grows it and kicks the aim.
	const FAttackStats& Stats = Volley.Stats;
	Volley.SpreadDegrees = Spread.Get(Now, Stats.SpreadRecovery);
	Follow(ShotVolley::Fire(Shooter, Volley));
	Spread.AddShot(Now, Stats.SpreadRecovery, Stats.SpreadPerShot, Stats.SpreadMax);
	ShotVolley::PlayRecoil(Shooter, Stats);
	AddHeat(Heat);
	const FShotAim Aim = FShotAim::Compute(Shooter, Stats.FireEndDistance);
	CountShot(Aim.Muzzle, ShotMath::AimDirection(Aim.Muzzle, Aim.AimPoint, Aim.ViewDirection), Stats.Damage.GetTotal());
}

int32 UItemAttackAbility::FireFrom_Implementation(const FVector& Location, const TArray<FVector>& Directions, AActor* Ignored)
{
	const FItemBuildValues* Values = GetBuildValues();
	if (!Values || !ItemAttackStats::HasRequiredPower(*Values))
	{
		return 0;
	}
	AActor& Shooter = *GetAvatarActorFromActorInfo();
	const FShotVolley Volley = MakeVolley(*Values);
	const int32 Room = ShotVolley::GetRoom(Shooter);
	int32 Fired = 0;
	for (const FVector& Direction : Directions)
	{
		const TArray<AShotProjectile*> Shots = ShotVolley::FireFrom(Shooter, Volley, Location, Direction, Ignored, Room - Fired);
		Follow(Shots);
		Fired += Shots.Num();
		if (!Shots.IsEmpty())
		{
			CountShot(Location, Direction, Volley.Stats.Damage.GetTotal());
		}
	}
	return Fired;
}

void UItemAttackAbility::Follow(const TArray<AShotProjectile*>& Shots)
{
	for (AShotProjectile* Shot : Shots)
	{
		Shot->GetEventDelegate().AddUObject(this, &ThisClass::HandleShotEvent);
		if (TriggerFlightTime > 0.f)
		{
			// The timer is the shot's: the end of the attack clears the timers of the ability.
			FTimerHandle Unused;
			GetWorld()->GetTimerManager().SetTimer(Unused, FTimerDelegate::CreateWeakLambda(Shot, [Attack = MakeWeakObjectPtr(this), Shot]
			{
				if (Attack.IsValid())
				{
					Attack->HandleFlightTime(*Shot);
				}
			}), TriggerFlightTime, false);
		}
	}
}

void UItemAttackAbility::HandleShotEvent(const FShotEvent& Event)
{
	FItemTrigger Trigger;
	switch (Event.Kind)
	{
	case EShotEvent::Hit:
		Trigger.Kind = Event.Target ? ItemTriggerTags::Item_Trigger_Hit_Target : ItemTriggerTags::Item_Trigger_Hit_World;
		break;
	case EShotEvent::Explosion:
		Trigger.Kind = ItemTriggerTags::Item_Trigger_Explosion;
		break;
	case EShotEvent::Kill:
		Trigger.Kind = ItemTriggerTags::Item_Trigger_Kill;
		break;
	case EShotEvent::Limit:
		Trigger.Kind = ItemTriggerTags::Item_Trigger_Limit;
		break;
	}
	Trigger.Location = Event.Location;
	Trigger.Normal = Event.Normal;
	Trigger.Direction = Event.Direction;
	Trigger.Target = Event.Target;
	Trigger.Amount = Event.Damage;
	Tell(Trigger); // not once the weapon has left its slot (R49)
}

void UItemAttackAbility::HandleFlightTime(const AShotProjectile& Shot)
{
	if (Shot.GetAttachParentActor())
	{
		return; // stuck in something: it does not fly
	}
	FItemTrigger Trigger;
	Trigger.Kind = ItemTriggerTags::Item_Trigger_Flight;
	Trigger.Location = Shot.GetActorLocation();
	Trigger.Direction = Shot.GetVelocity().GetSafeNormal();
	Trigger.Amount = TriggerFlightTime;
	Tell(Trigger);
}

void UItemAttackAbility::CountShot(const FVector& Location, const FVector& Direction, const float Damage)
{
	++ShotsFired;
	if (TriggerEveryShots <= 0 || ShotsFired % TriggerEveryShots != 0)
	{
		return;
	}
	FItemTrigger Trigger;
	Trigger.Kind = ItemTriggerTags::Item_Trigger_Shot;
	Trigger.Location = Location;
	Trigger.Direction = Direction;
	Trigger.Amount = Damage;
	Tell(Trigger);
}

void UItemAttackAbility::Finish()
{
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}

void UItemAttackAbility::SetTimer(const float Delay, void (UItemAttackAbility::*Callback)())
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
EDataValidationResult UItemAttackAbility::IsDataValid(FDataValidationContext& Context) const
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
