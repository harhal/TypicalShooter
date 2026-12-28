#include "Enemies/Abilities/EnemyAbility.h"

#include "AbilitySystemComponent.h"
#include "Enemies/Abilities/EnemyCooldownEffect.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyPhasesComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/DataValidation.h"

namespace EnemyAbilityPrivate
{
	bool IsLineFree(const AEnemyCharacter& Enemy, const FVector& From, const AActor& To)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyAbilitySight), false, &Enemy);
		FHitResult Hit;
		return !Enemy.GetWorld()->LineTraceSingleByChannel(Hit, From, To.GetActorLocation(), ECC_Visibility, Params) || Hit.GetActor() == &To;
	}

	/** Of the enemy's phase, by the ability's asset tag. */
	float CooldownScale(const UEnemyAbility& Ability)
	{
		for (const FEnemyCooldownScale& Scaled : UEnemyPhasesComponent::Of(Ability.GetEnemy()).CooldownScales)
		{
			if (Ability.GetAssetTags().HasTag(Scaled.Ability))
			{
				return Scaled.Scale;
			}
		}
		return 1.f;
	}
}

UEnemyAbility::UEnemyAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	ActivationBlockedTags.AddTag(EnemyTags::State_Staggered);
}

bool UEnemyAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	if (!InTarget || Enemy.IsDead())
	{
		return false;
	}
	const bool bClose = Range <= 0.f || FVector::Dist(Enemy.GetActorLocation(), InTarget->GetActorLocation()) <= Range;
	return bClose && (!bNeedsSight || Sees(Enemy, *InTarget));
}

bool UEnemyAbility::Sees(const AEnemyCharacter& Enemy, const AActor& Seen)
{
	return EnemyAbilityPrivate::IsLineFree(Enemy, Enemy.GetPawnViewLocation(), Seen);
}

bool UEnemyAbility::IsWayFree(const AEnemyCharacter& Enemy, const AActor& InTarget)
{
	return EnemyAbilityPrivate::IsLineFree(Enemy, Enemy.GetActorLocation(), InTarget);
}

AEnemyCharacter* UEnemyAbility::GetEnemy() const
{
	return Cast<AEnemyCharacter>(GetAvatarActorFromActorInfo());
}

float UEnemyAbility::ScalePause(const float Seconds) const
{
	return Seconds * UEnemyPhasesComponent::Of(GetEnemy()).PauseScale;
}

void UEnemyAbility::HoldFacing(const bool bHold) const
{
	if (AEnemyCharacter* Enemy = GetEnemy())
	{
		Enemy->HoldFacing(bHold);
	}
}

void UEnemyAbility::Break()
{
	CancelAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true);
}

const FGameplayTagContainer* UEnemyAbility::GetCooldownTags() const
{
	CooldownTags.Reset();
	if (CooldownTag.IsValid())
	{
		CooldownTags.AddTag(CooldownTag);
	}
	return &CooldownTags;
}

void UEnemyAbility::ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (Cooldown <= 0.f || !CooldownTag.IsValid())
	{
		return;
	}
	const FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(Handle, ActorInfo, ActivationInfo,
		UEnemyCooldownEffect::StaticClass(), GetAbilityLevel(Handle, ActorInfo));
	Spec.Data->DynamicGrantedTags.AddTag(CooldownTag);
	Spec.Data->SetSetByCallerMagnitude(EnemyTags::Data_Duration, Cooldown * EnemyAbilityPrivate::CooldownScale(*this));
	ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, Spec);
}

void UEnemyAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	bCompleted = false;
	if (AEnemyCharacter* Enemy = GetEnemy())
	{
		if (bStandsStill)
		{
			Enemy->GetCharacterMovement()->StopMovementImmediately();
		}
		OnStarted(*Enemy);
	}
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UEnemyAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled)
{
	if (IsEndAbilityValid(Handle, ActorInfo))
	{
		bCompleted = !bWasCancelled;
		AEnemyCharacter* Enemy = GetEnemy();
		if (Enemy && !Enemy->IsActorBeingDestroyed())
		{
			HoldFacing(false);
			OnEnded(*Enemy, bWasCancelled);
			ApplyCooldown(Handle, ActorInfo, ActivationInfo);
		}
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

#if WITH_EDITOR
EDataValidationResult UEnemyAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (GetAssetTags().IsEmpty())
	{
		Context.AddError(INVTEXT("The behaviour tree cannot name the ability: Asset Tags."));
	}
	if (Cooldown > 0.f && !CooldownTag.IsValid())
	{
		Context.AddError(INVTEXT("The cooldown does not work without its tag: Cooldown Tag."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
