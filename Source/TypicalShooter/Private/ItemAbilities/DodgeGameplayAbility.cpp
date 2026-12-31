#include "ItemAbilities/DodgeGameplayAbility.h"

#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Content/ProblemText.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ItemAbilities/ItemTrigger.h"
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
	if (ACharacter* Character = ActorInfo ? Cast<ACharacter>(ActorInfo->AvatarActor.Get()) : nullptr)
	{
		StopWatching(*Character);
	}
	const bool bWasDashing = bDashing;
	bDashing = false;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	if (bWasDashing)
	{
		TellDash(ItemTriggerTags::Item_Trigger_Dodge_End);
	}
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
	ACharacter* Character = CastChecked<ACharacter>(CurrentActorInfo->AvatarActor.Get());
	const float Heat = GetItemProperty(ItemBuildTags::Item_Property_HeatPerUse);
	const bool bPassesEnemies = HasItemTrait(ItemBuildTags::Item_Trait_PassesEnemies);
	DashDirection = Direction;
	float Distance = GetItemProperty(ItemBuildTags::Item_Property_DodgeDistance);
	if (bPassesEnemies && !Direction.IsZero())
	{
		Distance = Passing.Start(*Character, Direction, Distance);
	}
	// The slot may have changed while the server waited for the direction; or there is no place behind an enemy right ahead.
	if (Direction.IsZero() || !IsReady() || Distance <= 0.f || (Character->HasAuthority() && Heat > 0.f && !AddHeat(Heat)))
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}
	Watch(*Character, bPassesEnemies);
	// Falls on in the air, and goes on no faster than it runs.
	UAbilityTask_ApplyRootMotionConstantForce* Task = UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(this,
		NAME_None, Direction, Speed, Distance / Speed, false, nullptr, ERootMotionFinishVelocityMode::ClampVelocity,
		FVector::ZeroVector, Character->GetCharacterMovement()->GetMaxSpeed(), true);
	Task->OnFinish.AddDynamic(this, &ThisClass::HandleFinished);
	Task->ReadyForActivation();
	bDashing = true;
	TellDash(ItemTriggerTags::Item_Trigger_Dodge_Start);
}

void UDodgeGameplayAbility::HandleFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UDodgeGameplayAbility::Watch(ACharacter& Character, const bool bPassesEnemies)
{
	if (!bPassesEnemies)
	{
		Character.GetCapsuleComponent()->OnComponentHit.AddUniqueDynamic(this, &ThisClass::HandleHit);
	}
	else if (Character.HasAuthority())
	{
		Character.OnCharacterMovementUpdated.AddUniqueDynamic(this, &ThisClass::HandleMoved);
	}
}

void UDodgeGameplayAbility::StopWatching(ACharacter& Character)
{
	Character.GetCapsuleComponent()->OnComponentHit.RemoveDynamic(this, &ThisClass::HandleHit);
	Character.OnCharacterMovementUpdated.RemoveDynamic(this, &ThisClass::HandleMoved);
	Passing.Stop(Character);
}

void UDodgeGameplayAbility::HandleHit(UPrimitiveComponent* OwnComponent, AActor* Other, UPrimitiveComponent* OtherComponent, FVector Impulse, const FHitResult& Hit)
{
	ACharacter* Character = CastChecked<ACharacter>(CurrentActorInfo->AvatarActor.Get());
	const bool bAhead = Other && ((Other->GetActorLocation() - Character->GetActorLocation()) | DashDirection) > 0.0;
	if (!bAhead || !FDodgeEnemies::IsEnemy(Other))
	{
		return;
	}
	FVector& Velocity = Character->GetCharacterMovement()->Velocity;
	Velocity = FVector(0.0, 0.0, Velocity.Z);
	// The server runs into the enemy by itself: a client's word would end its dash before that.
	const bool bOnServer = Character->HasAuthority();
	TriggerEnemy(ItemTriggerTags::Item_Trigger_Dodge_Collision, *Other, Hit.ImpactPoint, Hit.ImpactNormal);
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, bOnServer, false);
}

void UDodgeGameplayAbility::HandleMoved(float DeltaSeconds, FVector OldLocation, FVector OldVelocity)
{
	for (const FDodgeEnemies::FPassed& Passed : Passing.TakePassed(*CastChecked<ACharacter>(CurrentActorInfo->AvatarActor.Get()), OldLocation, DashDirection))
	{
		TriggerEnemy(ItemTriggerTags::Item_Trigger_Dodge_Pass, *Passed.Enemy, Passed.Location, FVector::ZeroVector);
	}
}

void UDodgeGameplayAbility::TriggerEnemy(const FGameplayTag& Kind, AActor& Enemy, const FVector& Location, const FVector& Normal)
{
	FItemTrigger Trigger;
	Trigger.Kind = Kind;
	Trigger.Location = Location;
	Trigger.Normal = Normal;
	Trigger.Direction = DashDirection;
	Trigger.Target = &Enemy;
	Tell(Trigger);
}

void UDodgeGameplayAbility::TellDash(const FGameplayTag& Kind)
{
	FItemTrigger Trigger = MakeTrigger(Kind);
	Trigger.Direction = DashDirection;
	Tell(Trigger);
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
