#include "Enemies/EnemyStateTreeConditions.h"

#include "Enemies/EnemyAIController.h"
#include "StateTreeExecutionContext.h"

bool FEnemyHasRoleCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData<FInstanceDataType>(*this);
	const AEnemyAIController* Controller = Cast<AEnemyAIController>(Data.Controller);
	EEnemyRole Role;
	return Controller && Controller->GetCoordinatedRole(Role) && Role == Data.Role;
}

bool FEnemyNotCoordinatedCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData<FInstanceDataType>(*this);
	const AEnemyAIController* Controller = Cast<AEnemyAIController>(Data.Controller);
	EEnemyRole Role;
	return !Controller || !Controller->GetCoordinatedRole(Role);
}

bool EnemyCoverPose::Matches(const EEnemyTacticalState State, const EEnemyCoverPose Pose)
{
	const bool bHidden = State == EEnemyTacticalState::InCover;
	const bool bPeeking = State == EEnemyTacticalState::Peeking;
	switch (Pose)
	{
	case EEnemyCoverPose::InCover: return bHidden || bPeeking;
	case EEnemyCoverPose::Hidden: return bHidden;
	case EEnemyCoverPose::Peeking: return bPeeking;
	default: return !bHidden && !bPeeking;
	}
}

bool FEnemyCoverPoseCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData<FInstanceDataType>(*this);
	const AEnemyAIController* Controller = Cast<AEnemyAIController>(Data.Controller);
	return Controller && EnemyCoverPose::Matches(Controller->GetTacticalState(), Data.Pose);
}
