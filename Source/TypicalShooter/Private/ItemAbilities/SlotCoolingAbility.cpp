#include "ItemAbilities/SlotCoolingAbility.h"

#include "AbilitySystemComponent.h"
#include "Animation/CharacterActionAnimComponent.h"
#include "Animation/CharacterActionTags.h"
#include "Engine/World.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Misc/DataValidation.h"
#include "TimerManager.h"

USlotCoolingAbility::USlotCoolingAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	bReplicateInputDirectly = true; // the server ends it with the button
}

void USlotCoolingAbility::PressOverheat(const UAbilitySystemComponent& Asc, const int32 InputId)
{
	const AActor* Avatar = Asc.GetAvatarActor();
	USlotHeatComponent* AvatarHeat = Avatar ? Avatar->FindComponentByClass<USlotHeatComponent>() : nullptr;
	const FGameplayAbilitySpec* Spec = Asc.GetActivatableAbilities().FindByPredicate(
		[InputId](const FGameplayAbilitySpec& Each) { return Each.InputID == InputId && Cast<USlotCoolingAbility>(Each.Ability); });
	if (AvatarHeat && Spec && Spec->Ability->DoesAbilitySatisfyTagRequirements(Asc))
	{
		AvatarHeat->PressOverheat(CastChecked<USlotCoolingAbility>(Spec->Ability)->FindSlot(*Avatar));
	}
}

bool USlotCoolingAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	const USlotHeatComponent* AvatarHeat = Avatar ? Avatar->FindComponentByClass<USlotHeatComponent>() : nullptr;
	return AvatarHeat && AvatarHeat->GetHeat(FindSlot(*Avatar)) > 0.f
		&& Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void USlotCoolingAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	const AActor& Avatar = *ActorInfo->AvatarActor;
	Heat = Avatar.FindComponentByClass<USlotHeatComponent>();
	Slot = FindSlot(Avatar);
	// Another slot being cooled gives way: its ability hears of the change and ends before this one plays the cooling.
	Heat->SetActiveCooling(Slot, ActiveCooling);
	HeatChangedHandle = Heat->GetChangedDelegate().AddUObject(this, &ThisClass::HandleHeatChanged);
	if (UCharacterActionAnimComponent* Actions = Avatar.FindComponentByClass<UCharacterActionAnimComponent>())
	{
		Actions->SetHeldAction(CharacterActionTags::Action_CoolWeapon);
	}
	HandleHeatChanged();
}

void USlotCoolingAbility::InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo)
{
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void USlotCoolingAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ColdTimer);
	}
	if (USlotHeatComponent* HeatPtr = Heat.Get())
	{
		HeatPtr->GetChangedDelegate().Remove(HeatChangedHandle);
		if (HeatPtr->GetActivelyCooledSlot() == Slot)
		{
			HeatPtr->StopActiveCooling();
		}
	}
	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	if (UCharacterActionAnimComponent* Actions = Avatar ? Avatar->FindComponentByClass<UCharacterActionAnimComponent>() : nullptr)
	{
		Actions->SetHeldAction(FGameplayTag());
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void USlotCoolingAbility::HandleHeatChanged()
{
	if (!Heat.IsValid() || Heat->GetActivelyCooledSlot() != Slot)
	{
		Finish();
		return;
	}
	const float Time = Heat->GetTimeToCold(Slot).Get(0.f); // unset: nothing works in the slot any more
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.ClearTimer(ColdTimer);
	const FTimerDelegate OnCold = FTimerDelegate::CreateUObject(this, &ThisClass::Finish);
	if (Time > 0.f)
	{
		Timers.SetTimer(ColdTimer, OnCold, Time, false);
	}
	else
	{
		ColdTimer = Timers.SetTimerForNextTick(OnCold);
	}
}

void USlotCoolingAbility::Finish()
{
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}

#if WITH_EDITOR
EDataValidationResult USlotCoolingAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (ActiveCooling <= 0.f)
	{
		Context.AddError(INVTEXT("Cools nothing: Active Cooling."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
