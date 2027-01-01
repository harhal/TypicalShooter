#include "Enemies/TieParasiteTreeNodes.h"

#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/Types/EnemyTieParasite.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "OfficeWorkers/OfficeWorker.h"
#include "StateTreeExecutionContext.h"

namespace TieParasiteTreeNodes
{
	AEnemyTieParasite* GetParasite(const AAIController* Controller)
	{
		return IsValid(Controller) && !Controller->IsUnreachable() ? Cast<AEnemyTieParasite>(Controller->GetPawn()) : nullptr;
	}

	AActor* GetTarget(const AAIController* Controller)
	{
		const AEnemyAIController* Brain = Cast<AEnemyAIController>(Controller);
		return Brain && IsValid(Brain->GetTarget()) ? Brain->GetTarget() : nullptr;
	}

	/** Thrown to the edge of a ledge or into a corner, where no path starts: straight back to the navmesh. False: it is on it. */
	bool StepOntoNavmesh(AAIController& Controller, const UNavigationSystemV1& Nav)
	{
		const FVector Feet = Controller.GetPawn()->GetNavAgentLocation();
		const ANavigationData* Mesh = Nav.GetNavDataForProps(Controller.GetNavAgentPropertiesRef(), Feet);
		FNavLocation Found;
		if (Nav.ProjectPointToNavigation(Feet, Found, INVALID_NAVEXTENT, Mesh)
			|| !Nav.ProjectPointToNavigation(Feet, Found, GetDefault<UEnemyCoordinationSettings>()->CoverScore.SelfNavExtent, Mesh))
		{
			return false;
		}
		return Controller.MoveToLocation(Found.Location, -1.f, false, false, false, true, nullptr, false) != EPathFollowingRequestResult::Failed;
	}

	/** False: there is no way. */
	bool GoBeside(AAIController& Controller, const AActor& Target, const float Distance)
	{
		const FVector Aside = (Controller.GetPawn()->GetActorLocation() - Target.GetActorLocation()).GetSafeNormal2D();
		const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Controller.GetWorld());
		const bool bPaths = Nav && Nav->GetDefaultNavDataInstance(); // none in tests: straight lines
		if (bPaths && StepOntoNavmesh(Controller, *Nav))
		{
			return true;
		}
		const FVector Place = Target.GetActorLocation() - FVector(0.0, 0.0, Target.GetSimpleCollisionHalfHeight()) + Distance * Aside;
		return Controller.MoveToLocation(Place, -1.f, false, bPaths, bPaths, true, nullptr, false) != EPathFollowingRequestResult::Failed;
	}
}

bool FTieOnHostCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const AEnemyTieParasite* Parasite = TieParasiteTreeNodes::GetParasite(Data.Controller);
	return Parasite && (Parasite->GetHost() != nullptr) != Data.bInvert;
}

EStateTreeRunStatus FTieApproachTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AEnemyTieParasite* Parasite = TieParasiteTreeNodes::GetParasite(Data.Controller);
	AActor* Target = TieParasiteTreeNodes::GetTarget(Data.Controller);
	if (!Parasite || !Target)
	{
		return EStateTreeRunStatus::Running;
	}
	Data.SinceRepath += DeltaTime;
	if (Target == Data.Approached && Data.SinceRepath < Data.RepathTime)
	{
		return EStateTreeRunStatus::Running;
	}
	Data.Approached = Target;
	Data.SinceRepath = 0.f;
	const bool bThere = FVector::Dist2D(Parasite->GetActorLocation(), Target->GetActorLocation()) <= Data.Distance;
	if (!bThere && !TieParasiteTreeNodes::GoBeside(*Data.Controller, *Target, Data.Distance))
	{
		Parasite->SkipTarget(*Target);
	}
	return EStateTreeRunStatus::Running;
}

void FTieApproachTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.Approached = nullptr;
	if (TieParasiteTreeNodes::GetParasite(Data.Controller))
	{
		Data.Controller->StopMovement();
	}
}

EStateTreeRunStatus FTieRideTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	AEnemyTieParasite* Parasite = TieParasiteTreeNodes::GetParasite(Data.Controller);
	const AActor* Target = TieParasiteTreeNodes::GetTarget(Data.Controller);
	if (Parasite && Target)
	{
		Parasite->DriveHostTo(*Target);
	}
	else if (Parasite)
	{
		Parasite->StopHost();
	}
	return EStateTreeRunStatus::Running;
}

void FTieRideTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (AEnemyTieParasite* Parasite = TieParasiteTreeNodes::GetParasite(Context.GetInstanceData(*this).Controller))
	{
		Parasite->StopHost();
	}
}
