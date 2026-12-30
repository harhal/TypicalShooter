#include "Movement/SprintGameplayAbility.h"

#include "Carry/CarryTags.h"
#include "GameFramework/Character.h"
#include "Movement/MovementTags.h"
#include "Movement/TSCharacterMovementComponent.h"

USprintGameplayAbility::USprintGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	SetAssetTags(FGameplayTagContainer(MovementTags::Ability_Movement_Sprint));
	ActivationBlockedTags.AddTag(CarryTags::State_HandsFull);
}

UTSCharacterMovementComponent* USprintGameplayAbility::GetMovement(const FGameplayAbilityActorInfo* ActorInfo)
{
	const ACharacter* Character = ActorInfo ? Cast<ACharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	return Character ? Cast<UTSCharacterMovementComponent>(Character->GetCharacterMovement()) : nullptr;
}

bool USprintGameplayAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return GetMovement(ActorInfo) && Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void USprintGameplayAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	// Both the owning client and the server request it: the client's request reaches the server's moves in the saved
	// moves' flags anyway; the server's own request matters for server-controlled characters.
	GetMovement(ActorInfo)->SetStateRequested(MovementTags::Movement_State_Sprinting, true);
}

void USprintGameplayAbility::InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo)
{
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void USprintGameplayAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled)
{
	if (UTSCharacterMovementComponent* Movement = GetMovement(ActorInfo))
	{
		Movement->SetStateRequested(MovementTags::Movement_State_Sprinting, false);
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
