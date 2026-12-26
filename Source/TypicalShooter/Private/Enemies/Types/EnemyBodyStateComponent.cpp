#include "Enemies/Types/EnemyBodyStateComponent.h"

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/EnemyCharacter.h"
#include "Net/UnrealNetwork.h"

void UEnemyBodyStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UEnemyBodyStateComponent, State);
}

void UEnemyBodyStateComponent::BeginPlay()
{
	Super::BeginPlay();
	OnStateChanged.Broadcast(State, true);
}

void UEnemyBodyStateComponent::Follow(const FGameplayTag& Ability)
{
	const AEnemyCharacter* Enemy = CastChecked<AEnemyCharacter>(GetOwner());
	const UEnemyAbilitiesComponent* Abilities = Enemy->GetAbilities();
	const bool bUsing = Abilities->IsUsing(Ability);
	if (bWasUsing && !bUsing)
	{
		Outcome = Abilities->Find(Ability)->WasCompleted() ? EEnemyBodyState::AbilityDone : EEnemyBodyState::AbilityBroken;
	}
	bWasUsing = bUsing;
	if (Enemy->IsStaggered())
	{
		Outcome = EEnemyBodyState::Calm; // the stagger showed the break already
	}
	SetState(Enemy->IsDead() ? EEnemyBodyState::Death
		: Enemy->IsStaggered() ? EEnemyBodyState::Stagger
		: bUsing ? EEnemyBodyState::Ability
		: Outcome);
}

void UEnemyBodyStateComponent::SetState(const EEnemyBodyState NewState)
{
	if (NewState != State)
	{
		State = NewState;
		GetOwner()->ForceNetUpdate();
		OnStateChanged.Broadcast(State, false);
	}
}

void UEnemyBodyStateComponent::OnRep_State()
{
	if (HasBegunPlay()) // a state replicated earlier is told by BeginPlay
	{
		OnStateChanged.Broadcast(State, false);
	}
}
