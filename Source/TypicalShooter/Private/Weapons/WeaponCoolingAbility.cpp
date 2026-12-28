#include "Weapons/WeaponCoolingAbility.h"

#include "Animation/CharacterActionAnimComponent.h"
#include "Animation/CharacterActionTags.h"
#include "Engine/World.h"
#include "Misc/DataValidation.h"
#include "TimerManager.h"
#include "Weapons/ActiveWeaponComponent.h"
#include "Weapons/WeaponHeatComponent.h"

UWeaponCoolingAbility::UWeaponCoolingAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	bReplicateInputDirectly = true; // the server ends it with the button
}

bool UWeaponCoolingAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	const UWeaponHeatComponent* AvatarHeat = Avatar ? Avatar->FindComponentByClass<UWeaponHeatComponent>() : nullptr;
	const UActiveWeaponComponent* AvatarWeapons = Avatar ? Avatar->FindComponentByClass<UActiveWeaponComponent>() : nullptr;
	return AvatarHeat && AvatarWeapons && AvatarHeat->GetHeat(AvatarWeapons->GetActiveSlot()) > 0.f
		&& Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UWeaponCoolingAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	const AActor& Avatar = *ActorInfo->AvatarActor;
	Heat = Avatar.FindComponentByClass<UWeaponHeatComponent>();
	Weapons = Avatar.FindComponentByClass<UActiveWeaponComponent>();
	HeatChangedHandle = Heat->GetChangedDelegate().AddUObject(this, &ThisClass::WaitForCold);
	WeaponChangedHandle = Weapons->GetChangedDelegate().AddUObject(this, &ThisClass::Finish);
	Heat->SetActiveCooling(Weapons->GetActiveSlot(), ActiveCooling);
	WaitForCold();
	if (UCharacterActionAnimComponent* Actions = Avatar.FindComponentByClass<UCharacterActionAnimComponent>())
	{
		Actions->SetHeldAction(CharacterActionTags::Action_CoolWeapon);
	}
}

void UWeaponCoolingAbility::InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo)
{
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UWeaponCoolingAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ColdTimer);
	}
	if (UActiveWeaponComponent* WeaponsPtr = Weapons.Get())
	{
		WeaponsPtr->GetChangedDelegate().Remove(WeaponChangedHandle);
	}
	if (UWeaponHeatComponent* HeatPtr = Heat.Get())
	{
		HeatPtr->GetChangedDelegate().Remove(HeatChangedHandle);
		HeatPtr->StopActiveCooling();
	}
	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	if (UCharacterActionAnimComponent* Actions = Avatar ? Avatar->FindComponentByClass<UCharacterActionAnimComponent>() : nullptr)
	{
		Actions->SetHeldAction(FGameplayTag());
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UWeaponCoolingAbility::WaitForCold()
{
	const TOptional<float> Time = Heat.IsValid() ? Heat->GetTimeToCold(Heat->GetActivelyCooledSlot()) : TOptional<float>();
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.ClearTimer(ColdTimer);
	if (!Time.IsSet())
	{
		return; // never: the button ends it
	}
	const FTimerDelegate OnCold = FTimerDelegate::CreateUObject(this, &ThisClass::Finish);
	if (*Time > 0.f)
	{
		Timers.SetTimer(ColdTimer, OnCold, *Time, false);
	}
	else
	{
		ColdTimer = Timers.SetTimerForNextTick(OnCold);
	}
}

void UWeaponCoolingAbility::Finish()
{
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}

#if WITH_EDITOR
EDataValidationResult UWeaponCoolingAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (ActiveCooling <= 0.f)
	{
		Context.AddError(INVTEXT("Cools nothing: Active Cooling."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
