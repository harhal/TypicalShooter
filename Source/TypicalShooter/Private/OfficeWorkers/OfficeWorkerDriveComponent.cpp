#include "OfficeWorkers/OfficeWorkerDriveComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "NavigationData.h"
#include "NavigationSystem.h"
#include "OfficeWorkers/OfficeWorker.h"

UOfficeWorkerDriveComponent::UOfficeWorkerDriveComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UOfficeWorkerDriveComponent* UOfficeWorkerDriveComponent::TakeOver(AOfficeWorker& Worker)
{
	if (!Worker.HasAuthority() || Worker.IsActorBeingDestroyed() || IsDriven(Worker))
	{
		return nullptr;
	}
	UOfficeWorkerDriveComponent* Drive = NewObject<UOfficeWorkerDriveComponent>(&Worker);
	Drive->RegisterComponent();
	return Drive;
}

bool UOfficeWorkerDriveComponent::IsDriven(const AOfficeWorker& Worker)
{
	return Worker.FindComponentByClass<UOfficeWorkerDriveComponent>() != nullptr;
}

void UOfficeWorkerDriveComponent::OnRegister()
{
	Super::OnRegister();
	BlockWays(false);
}

void UOfficeWorkerDriveComponent::OnUnregister()
{
	BlockWays(true);
	Super::OnUnregister();
}

void UOfficeWorkerDriveComponent::BlockWays(const bool bBlock) const
{
	UPrimitiveComponent* Body = GetOwner() ? Cast<UPrimitiveComponent>(GetOwner()->GetRootComponent()) : nullptr;
	if (Body && !GetOwner()->IsActorBeingDestroyed())
	{
		Body->SetCanEverAffectNavigation(bBlock);
	}
}

void UOfficeWorkerDriveComponent::WalkTo(const AActor& NewGoal, const FOfficeWorkerGait& NewGait, const float NewStopWithin)
{
	Gait = NewGait;
	StopWithin = NewStopWithin;
	if (Goal != &NewGoal)
	{
		Goal = &NewGoal;
		FindWay();
	}
}

void UOfficeWorkerDriveComponent::Stop()
{
	Goal.Reset();
	Way.Reset();
}

void UOfficeWorkerDriveComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Goal.IsValid())
	{
		return;
	}
	SinceWay += DeltaTime;
	if (SinceWay >= Gait.RepathTime)
	{
		FindWay();
	}
	AActor& Worker = *GetOwner();
	const double Left = FVector::Dist2D(Goal->GetActorLocation(), Worker.GetActorLocation()) - StopWithin;
	const FVector ToNext = (GetNextPlace() - Worker.GetActorLocation()) * FVector(1.0, 1.0, 0.0);
	if (Left <= 0.0 || ToNext.IsNearlyZero())
	{
		return;
	}
	const FRotator Facing(0.0, ToNext.Rotation().Yaw, 0.0);
	Worker.SetActorRotation(FMath::RInterpConstantTo(Worker.GetActorRotation(), Facing, DeltaTime, Gait.TurnSpeed));
	Step(ToNext.GetClampedToMaxSize(FMath::Min(Gait.Speed * DeltaTime, Left)));
}

void UOfficeWorkerDriveComponent::FindWay()
{
	SinceWay = 0.f;
	const AActor& Worker = *GetOwner();
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const FNavAgentProperties Agent(Worker.GetSimpleCollisionRadius(), 2.f * Worker.GetSimpleCollisionHalfHeight());
	const FVector Feet = Worker.GetActorLocation() - FVector(0.0, 0.0, Worker.GetSimpleCollisionHalfHeight());
	const ANavigationData* Data = Nav ? Nav->GetNavDataForProps(Agent, Feet) : nullptr;
	if (!Data || !Goal.IsValid())
	{
		Way.Reset(); // no nav data (tests): straight to the goal
		return;
	}
	const FVector GoalFeet = Goal->GetActorLocation() - FVector(0.0, 0.0, Goal->GetSimpleCollisionHalfHeight());
	FPathFindingQuery Query(&Worker, *Data, Feet, GoalFeet);
	Query.SetAllowPartialPaths(true);
	const FPathFindingResult Found = Nav->FindPathSync(Agent, Query);
	if (Found.IsSuccessful() && Found.Path.IsValid())
	{
		Way.Reset();
		for (const FNavPathPoint& Point : Found.Path->GetPathPoints())
		{
			Way.Add(Point.Location);
		}
	}
	else if (Way.IsEmpty())
	{
		Way.Add(Feet); // no way yet: it stands, not through the walls
	}
}

FVector UOfficeWorkerDriveComponent::GetNextPlace()
{
	const FVector Here = GetOwner()->GetActorLocation();
	while (Way.Num() > 1 && FVector::DistSquared2D(Way[0], Here) <= FMath::Square(GetOwner()->GetSimpleCollisionRadius()))
	{
		Way.RemoveAt(0);
	}
	return Way.IsEmpty() ? Goal->GetActorLocation() : Way[0];
}

void UOfficeWorkerDriveComponent::Step(const FVector& Delta) const
{
	AActor& Worker = *GetOwner();
	const FVector From = Worker.GetActorLocation();
	const FVector Lift(0.0, 0.0, Gait.StepHeight);
	Worker.AddActorWorldOffset(Lift, true);
	const FVector Lifted = Worker.GetActorLocation() - From;
	FHitResult Hit;
	Worker.AddActorWorldOffset(Delta, true, &Hit);
	if (Hit.bBlockingHit)
	{
		const FVector Along = FVector::VectorPlaneProject((1.f - Hit.Time) * Delta, Hit.ImpactNormal.GetSafeNormal2D());
		Worker.AddActorWorldOffset(Along, true);
	}
	Worker.AddActorWorldOffset(-Lifted - Lift, true, &Hit);
	if (!Hit.bBlockingHit)
	{
		Worker.SetActorLocation(From); // no floor there
	}
}
