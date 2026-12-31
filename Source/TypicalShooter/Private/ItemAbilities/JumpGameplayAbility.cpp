#include "ItemAbilities/JumpGameplayAbility.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ItemAbilities/ItemTrigger.h"
#include "ItemBuild/ItemBuildSolver.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Movement/MovementAttributeSet.h"

namespace JumpGameplayAbilityPrivate
{
	ACharacter* GetCharacter(const FGameplayAbilityActorInfo* ActorInfo)
	{
		return ActorInfo ? Cast<ACharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	}

	const ACharacter& GetOwn(const ACharacter& Character) { return *Character.GetClass()->GetDefaultObject<ACharacter>(); }
}

UJumpGameplayAbility::UJumpGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void UJumpGameplayAbility::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);
	if (ActorInfo->IsNetAuthority())
	{
		TakeNumbers();
		ACharacter* Character = JumpGameplayAbilityPrivate::GetCharacter(ActorInfo);
		if (Character && GetItem())
		{
			JumpsMade = Character->JumpCurrentCount;
			Character->OnCharacterMovementUpdated.AddUniqueDynamic(this, &ThisClass::HandleMoved);
			Character->LandedDelegate.AddUniqueDynamic(this, &ThisClass::HandleLanded);
		}
	}
}

void UJumpGameplayAbility::OnBuildChanged_Implementation()
{
	Super::OnBuildChanged_Implementation();
	TakeNumbers();
}

void UJumpGameplayAbility::OnRemovedFromSlot_Implementation()
{
	Super::OnRemovedFromSlot_Implementation();
	// The next ability of the slot may know nothing of jumps.
	if (ACharacter* Character = JumpGameplayAbilityPrivate::GetCharacter(CurrentActorInfo))
	{
		Character->OnCharacterMovementUpdated.RemoveDynamic(this, &ThisClass::HandleMoved);
		Character->LandedDelegate.RemoveDynamic(this, &ThisClass::HandleLanded);
		const ACharacter& Own = JumpGameplayAbilityPrivate::GetOwn(*Character);
		Character->JumpMaxCount = Own.JumpMaxCount;
		SetSpeed(*Character, Own.GetCharacterMovement()->JumpZVelocity);
	}
}

void UJumpGameplayAbility::HandleMoved(float DeltaSeconds, FVector OldLocation, FVector OldVelocity)
{
	const int32 Before = JumpsMade;
	JumpsMade = CastChecked<ACharacter>(CurrentActorInfo->AvatarActor.Get())->JumpCurrentCount;
	if (JumpsMade > Before)
	{
		// Leaving the ground without a jump costs the first one: the jump after it is the second.
		Tell(MakeTrigger(JumpsMade == 1 ? ItemTriggerTags::Item_Trigger_Jump_Ground : ItemTriggerTags::Item_Trigger_Jump_Air));
	}
}

void UJumpGameplayAbility::HandleLanded(const FHitResult& Hit)
{
	JumpsMade = 0;
	Tell(MakeTrigger(ItemTriggerTags::Item_Trigger_Jump_Landing, -CurrentActorInfo->AvatarActor->GetVelocity().Z));
}

float UJumpGameplayAbility::GetNumber(const FGameplayTag& Property, const float Own) const
{
	const FItemBuildValues* Values = GetBuildValues();
	const float* Number = Values ? Values->Properties.Find(Property) : nullptr;
	return Number ? *Number : Own;
}

void UJumpGameplayAbility::TakeCount(ACharacter& Character) const
{
	Character.JumpMaxCount = FMath::FloorToInt32(GetNumber(ItemBuildTags::Item_Property_Jumps, JumpGameplayAbilityPrivate::GetOwn(Character).JumpMaxCount));
}

void UJumpGameplayAbility::TakeNumbers() const
{
	if (ACharacter* Character = JumpGameplayAbilityPrivate::GetCharacter(CurrentActorInfo))
	{
		TakeCount(*Character);
		SetSpeed(*Character, GetNumber(ItemBuildTags::Item_Property_JumpSpeed, JumpGameplayAbilityPrivate::GetOwn(*Character).GetCharacterMovement()->JumpZVelocity));
	}
}

void UJumpGameplayAbility::SetSpeed(const ACharacter& Character, const float Speed)
{
	UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(&Character);
	const FGameplayAttribute Attribute = UMovementAttributeSet::GetJumpVelocityAttribute();
	if (Asc && Asc->HasAttributeSetForAttribute(Attribute))
	{
		Asc->SetNumericAttributeBase(Attribute, Speed);
	}
}

bool UJumpGameplayAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	ACharacter* Character = JumpGameplayAbilityPrivate::GetCharacter(ActorInfo);
	if (Character)
	{
		TakeCount(*Character); // a client has the item later than the ability at times: every press looks anew
	}
	return Character && Character->CanJump()
		&& Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UJumpGameplayAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	// The movement component replicates the jump from the controlling machine; the server must not jump on its own.
	ACharacter* Character = JumpGameplayAbilityPrivate::GetCharacter(ActorInfo);
	if (Character && Character->IsLocallyControlled())
	{
		Character->Jump();
	}
}

void UJumpGameplayAbility::InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo)
{
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UJumpGameplayAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled)
{
	ACharacter* Character = JumpGameplayAbilityPrivate::GetCharacter(ActorInfo);
	if (Character && Character->IsLocallyControlled())
	{
		Character->StopJumping();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
