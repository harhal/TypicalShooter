#include "Enemies/EnemyAbilityTreeNodes.h"

#include "AbilitySystemComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyCharacter.h"
#include "StateTreeExecutionContext.h"

namespace EnemyAbilityTreeNodes
{
	AEnemyCharacter* EnemyOf(const AAIController* Controller)
	{
		return Controller ? Cast<AEnemyCharacter>(Controller->GetPawn()) : nullptr;
	}

	/** The abilities to break on leaving a state; none while the world with the enemy is being destroyed. */
	void Break(const FEnemyAbilityTaskInstanceData& Data)
	{
		const AEnemyCharacter* Enemy = IsValid(Data.Controller) && !Data.Controller->IsUnreachable() ? EnemyOf(Data.Controller) : nullptr;
		if (IsValid(Enemy) && !Enemy->IsUnreachable())
		{
			Enemy->GetAbilities()->Cancel(Data.Ability);
		}
	}
}

EStateTreeRunStatus FEnemyUseAbilityTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const AEnemyAIController* Controller = Cast<AEnemyAIController>(Data.Controller);
	const AEnemyCharacter* Enemy = EnemyAbilityTreeNodes::EnemyOf(Controller);
	return Enemy && Enemy->GetAbilities()->Use(Data.Ability, Controller->GetTarget()) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
}

EStateTreeRunStatus FEnemyUseAbilityTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const AEnemyCharacter* Enemy = EnemyAbilityTreeNodes::EnemyOf(Data.Controller);
	const UEnemyAbility* Ability = Enemy ? Enemy->GetAbilities()->Find(Data.Ability) : nullptr;
	if (Ability && Ability->IsActive())
	{
		return EStateTreeRunStatus::Running;
	}
	return Ability && Ability->WasCompleted() ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;
}

void FEnemyUseAbilityTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	EnemyAbilityTreeNodes::Break(Context.GetInstanceData(*this));
}

EStateTreeRunStatus FEnemyKeepUsingAbilityTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const AEnemyAIController* Controller = Cast<AEnemyAIController>(Data.Controller);
	if (const AEnemyCharacter* Enemy = EnemyAbilityTreeNodes::EnemyOf(Controller))
	{
		Enemy->GetAbilities()->Use(Data.Ability, Controller->GetTarget()); // nothing happens while it cannot
	}
	return EStateTreeRunStatus::Running;
}

void FEnemyKeepUsingAbilityTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	EnemyAbilityTreeNodes::Break(Context.GetInstanceData(*this));
}

EStateTreeRunStatus FEnemyStandStaggeredTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	return Tick(Context, 0.f);
}

EStateTreeRunStatus FEnemyStandStaggeredTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetInstanceData(*this).Controller);
	return Controller && Controller->StandStaggered() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
}

bool FEnemyCanUseAbilityCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const AEnemyAIController* Controller = Cast<AEnemyAIController>(Data.Controller);
	const AEnemyCharacter* Enemy = EnemyAbilityTreeNodes::EnemyOf(Controller);
	return Enemy && (!Data.bAsAttack || Controller->MayAttack()) && Enemy->GetAbilities()->CanUse(Data.Ability, Controller->GetTarget());
}

bool FEnemyHasTagCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const AEnemyCharacter* Enemy = EnemyAbilityTreeNodes::EnemyOf(Data.Controller);
	return Enemy && Enemy->GetAbilitySystemComponent()->HasMatchingGameplayTag(Data.Tag) != Data.bInvert;
}
