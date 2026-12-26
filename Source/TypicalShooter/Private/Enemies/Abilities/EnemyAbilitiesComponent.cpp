#include "Enemies/Abilities/EnemyAbilitiesComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/EnemyCharacter.h"

void UEnemyAbilitiesComponent::Grant()
{
	const AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner());
	UAbilitySystemComponent* Gas = GetGas();
	if (!Enemy || !Enemy->HasAuthority() || !Gas)
	{
		return;
	}
	for (const TSubclassOf<UEnemyAbility>& Ability : Abilities)
	{
		if (Ability)
		{
			Gas->GiveAbility(FGameplayAbilitySpec(Ability, Enemy->GetEnemyLevel(), INDEX_NONE, GetOwner()));
		}
	}
}

UEnemyAbility* UEnemyAbilitiesComponent::Find(const FGameplayTag Tag) const
{
	const TArray<UEnemyAbility*> Granted = GetGranted();
	UEnemyAbility* const* Found = Granted.FindByPredicate([Tag](const UEnemyAbility* Ability) { return Ability->GetAssetTags().HasTag(Tag); });
	return Found ? *Found : nullptr;
}

bool UEnemyAbilitiesComponent::CanUse(const FGameplayTag Tag, const AActor* Target) const
{
	const UEnemyAbility* Ability = Find(Tag);
	const AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner());
	return Ability && Enemy && !Ability->IsActive() && Ability->CanReach(*Enemy, Target)
		&& Ability->CanActivateAbility(Ability->GetCurrentAbilitySpecHandle(), Ability->GetCurrentActorInfo());
}

bool UEnemyAbilitiesComponent::Use(const FGameplayTag Tag, AActor* Target)
{
	if (!CanUse(Tag, Target))
	{
		return false;
	}
	UEnemyAbility* Ability = Find(Tag);
	Ability->SetTarget(Target);
	return GetGas()->TryActivateAbility(Ability->GetCurrentAbilitySpecHandle());
}

bool UEnemyAbilitiesComponent::IsUsing(const FGameplayTag Tag) const
{
	const UEnemyAbility* Ability = Find(Tag);
	return Ability && Ability->IsActive();
}

void UEnemyAbilitiesComponent::Cancel(const FGameplayTag Tag)
{
	if (const UEnemyAbility* Ability = Find(Tag); Ability && Ability->IsActive())
	{
		GetGas()->CancelAbilityHandle(Ability->GetCurrentAbilitySpecHandle());
	}
}

void UEnemyAbilitiesComponent::CancelAll()
{
	for (const UEnemyAbility* Ability : GetGranted())
	{
		if (Ability->IsActive())
		{
			GetGas()->CancelAbilityHandle(Ability->GetCurrentAbilitySpecHandle());
		}
	}
}

void UEnemyAbilitiesComponent::EndAll()
{
	for (UEnemyAbility* Ability : GetGranted())
	{
		if (Ability->IsActive())
		{
			Ability->SetCanBeCanceled(true);
		}
	}
	CancelAll();
}

void UEnemyAbilitiesComponent::TickUses(const float DeltaSeconds)
{
	AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner());
	for (UEnemyAbility* Ability : GetGranted())
	{
		if (Enemy && Ability->IsActive())
		{
			Ability->TickUse(*Enemy, DeltaSeconds);
		}
	}
}

bool UEnemyAbilitiesComponent::HasAttackReaching(const AActor* Target) const
{
	const AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner());
	return Enemy && GetGranted().ContainsByPredicate([Enemy, Target](const UEnemyAbility* Ability)
	{
		return Ability->bAttack && Ability->CanReach(*Enemy, Target);
	});
}

bool UEnemyAbilitiesComponent::IsStandingStill() const
{
	return GetGranted().ContainsByPredicate([](const UEnemyAbility* Ability) { return Ability->IsActive() && Ability->bStandsStill; });
}

UAbilitySystemComponent* UEnemyAbilitiesComponent::GetGas() const
{
	return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
}

TArray<UEnemyAbility*> UEnemyAbilitiesComponent::GetGranted() const
{
	TArray<UEnemyAbility*> Granted;
	if (const UAbilitySystemComponent* Gas = GetGas())
	{
		for (const FGameplayAbilitySpec& Spec : Gas->GetActivatableAbilities())
		{
			if (UEnemyAbility* Ability = Cast<UEnemyAbility>(Spec.GetPrimaryInstance()))
			{
				Granted.Add(Ability);
			}
		}
	}
	return Granted;
}
