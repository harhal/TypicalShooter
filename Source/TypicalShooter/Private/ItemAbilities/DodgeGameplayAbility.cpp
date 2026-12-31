#include "ItemAbilities/DodgeGameplayAbility.h"

#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "AbilitySystemComponent.h"
#include "Content/ProblemText.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Misc/DataValidation.h"
#include "Movement/MovementTags.h"

UDodgeGameplayAbility::UDodgeGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	SetAssetTags(FGameplayTagContainer(MovementTags::Ability_Movement_Dodge));
}

bool UDodgeGameplayAbility::IsReady() const
{
	return GetItemProperty(ItemBuildTags::Item_Property_DodgeDistance) > 0.f && GetItemProperty(ItemBuildTags::Item_Property_MaxHeat) > 0.f && !IsJammed();
}

bool UDodgeGameplayAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const ACharacter* Character = ActorInfo ? Cast<ACharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	return Character && Speed > 0.f && IsReady()
		&& Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UDodgeGameplayAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	const ACharacter* Character = CastChecked<ACharacter>(ActorInfo->AvatarActor.Get());
	if (!Character->IsLocallyControlled())
	{
		WaitForDirection();
		return;
	}
	const FVector Direction = FindDirection(*Character);
	if (!Character->HasAuthority())
	{
		SendDirection(Direction);
	}
	Dash(Direction);
}

void UDodgeGameplayAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled)
{
	UAbilitySystemComponent* Asc = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (Asc && DirectionHandle.IsValid())
	{
		Asc->AbilityTargetDataSetDelegate(Handle, ActivationInfo.GetActivationPredictionKey()).Remove(DirectionHandle);
		DirectionHandle.Reset();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

FVector UDodgeGameplayAbility::FindDirection(const ACharacter& Character)
{
	// The input of this frame may be not moved by yet.
	for (const FVector& Input : { Character.GetPendingMovementInputVector(), Character.GetLastMovementInputVector() })
	{
		if (!Input.GetSafeNormal2D().IsZero())
		{
			return Input.GetSafeNormal2D();
		}
	}
	return Character.GetActorForwardVector().GetSafeNormal2D();
}

void UDodgeGameplayAbility::SendDirection(const FVector& Direction) const
{
	FGameplayAbilityTargetData_LocationInfo* Data = new FGameplayAbilityTargetData_LocationInfo();
	Data->TargetLocation.LocationType = EGameplayAbilityTargetingLocationType::LiteralTransform;
	Data->TargetLocation.LiteralTransform.SetLocation(Direction);
	UAbilitySystemComponent* Asc = CurrentActorInfo->AbilitySystemComponent.Get();
	Asc->CallServerSetReplicatedTargetData(CurrentSpecHandle, CurrentActivationInfo.GetActivationPredictionKey(),
		FGameplayAbilityTargetDataHandle(Data), FGameplayTag(), Asc->ScopedPredictionKey);
}

void UDodgeGameplayAbility::WaitForDirection()
{
	UAbilitySystemComponent* Asc = CurrentActorInfo->AbilitySystemComponent.Get();
	const FPredictionKey Key = CurrentActivationInfo.GetActivationPredictionKey();
	DirectionHandle = Asc->AbilityTargetDataSetDelegate(CurrentSpecHandle, Key).AddUObject(this, &ThisClass::HandleDirection);
	Asc->CallReplicatedTargetDataDelegatesIfSet(CurrentSpecHandle, Key); // it may have come first
}

void UDodgeGameplayAbility::HandleDirection(const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ApplicationTag)
{
	const FGameplayAbilityTargetData* First = Data.Get(0);
	const FVector Direction = First && First->HasEndPoint() ? First->GetEndPoint().GetSafeNormal2D() : FVector::ZeroVector;
	CurrentActorInfo->AbilitySystemComponent->ConsumeClientReplicatedTargetData(CurrentSpecHandle,
		CurrentActivationInfo.GetActivationPredictionKey());
	Dash(Direction);
}

void UDodgeGameplayAbility::Dash(const FVector& Direction)
{
	const ACharacter* Character = CastChecked<ACharacter>(CurrentActorInfo->AvatarActor.Get());
	const float Distance = GetItemProperty(ItemBuildTags::Item_Property_DodgeDistance);
	const float Heat = GetItemProperty(ItemBuildTags::Item_Property_HeatPerUse);
	// The slot may have changed while the server waited for the direction.
	if (Direction.IsZero() || !IsReady() || (Character->HasAuthority() && Heat > 0.f && !AddHeat(Heat)))
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}
	// Falls on in the air, and goes on no faster than it runs.
	UAbilityTask_ApplyRootMotionConstantForce* Task = UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(this,
		NAME_None, Direction, Speed, Distance / Speed, false, nullptr, ERootMotionFinishVelocityMode::ClampVelocity,
		FVector::ZeroVector, Character->GetCharacterMovement()->GetMaxSpeed(), true);
	Task->OnFinish.AddDynamic(this, &ThisClass::HandleFinished);
	Task->ReadyForActivation();
}

void UDodgeGameplayAbility::HandleFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

#if WITH_EDITOR
EDataValidationResult UDodgeGameplayAbility::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (Speed <= 0.f && !GetClass()->HasAnyClassFlags(CLASS_Abstract))
	{
		Context.AddError(FText::FromString(PROBLEM_TEXT(TEXT("The dodge has no speed"))));
		return EDataValidationResult::Invalid;
	}
	return Result;
}
#endif
