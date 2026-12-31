#include "Enemies/EnemyWalkTreeNodes.h"

#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyCharacter.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "StateTreeExecutionContext.h"

namespace EnemyWalkTreeNodes
{
	/** Null without nav data (tests): then straight lines are walked. */
	UNavigationSystemV1* GetNavigation(const AAIController& Controller)
	{
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Controller.GetWorld());
		return Nav && Nav->GetDefaultNavDataInstance() ? Nav : nullptr;
	}

	/** A random place to walk to; false: none was found. */
	bool FindPlace(const AAIController& Controller, const float Radius, FVector& OutPlace)
	{
		const FVector From = Controller.GetPawn()->GetActorLocation();
		if (UNavigationSystemV1* Nav = GetNavigation(Controller))
		{
			FNavLocation Found;
			const bool bFound = Nav->GetRandomReachablePointInRadius(From, Radius, Found);
			OutPlace = Found.Location;
			return bFound;
		}
		OutPlace = From + FVector(FMath::RandPointInCircle(Radius), 0.0);
		return true;
	}

	bool IsWalking(const AAIController& Controller)
	{
		return Controller.GetMoveStatus() != EPathFollowingStatus::Idle;
	}

	void Stop(AAIController* Controller)
	{
		if (IsValid(Controller) && !Controller->IsUnreachable() && Controller->GetPawn())
		{
			Controller->StopMovement();
		}
	}
}

EStateTreeRunStatus FEnemyGoToTargetTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	using namespace EnemyWalkTreeNodes;
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	AEnemyAIController* Controller = Cast<AEnemyAIController>(Data.Controller);
	AEnemyCharacter* Enemy = Controller ? Cast<AEnemyCharacter>(Controller->GetPawn()) : nullptr;
	AActor* Target = Controller ? Controller->GetTarget() : nullptr;
	const UPathFollowingComponent* Walk = Controller ? Controller->GetPathFollowingComponent() : nullptr;
	if (!Enemy || !IsValid(Target) || !Walk || (IsWalking(*Controller) && Walk->GetMoveGoal() == Target))
	{
		return EStateTreeRunStatus::Running;
	}
	const bool bPaths = GetNavigation(*Controller) != nullptr;
	if (Controller->MoveToActor(Target, Data.AcceptanceRadius, true, bPaths, true, nullptr, false) == EPathFollowingRequestResult::Failed)
	{
		Enemy->SkipTarget(*Target);
	}
	return EStateTreeRunStatus::Running;
}

void FEnemyGoToTargetTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	EnemyWalkTreeNodes::Stop(Context.GetInstanceData(*this).Controller);
}

EStateTreeRunStatus FEnemyWanderTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	using namespace EnemyWalkTreeNodes;
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (!Data.Controller || !Data.Controller->GetPawn() || IsWalking(*Data.Controller))
	{
		return EStateTreeRunStatus::Running;
	}
	Data.Stood += DeltaTime;
	FVector Place;
	if (Data.Stood >= Data.Pause && FindPlace(*Data.Controller, Data.Radius, Place))
	{
		Data.Stood = 0.f;
		const bool bPaths = GetNavigation(*Data.Controller) != nullptr;
		Data.Controller->MoveToLocation(Place, -1.f, true, bPaths);
	}
	return EStateTreeRunStatus::Running;
}

void FEnemyWanderTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	EnemyWalkTreeNodes::Stop(Context.GetInstanceData(*this).Controller);
}

bool FEnemyHasTargetCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const AEnemyAIController* Controller = Cast<AEnemyAIController>(Data.Controller);
	return Controller && (Controller->GetTarget() != nullptr) != Data.bInvert;
}
