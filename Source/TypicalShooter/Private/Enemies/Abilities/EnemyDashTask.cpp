#include "Enemies/Abilities/EnemyDashTask.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Movement/TSCharacterMovementComponent.h"

namespace EnemyDashTaskPrivate
{
	UTSCharacterMovementComponent* MovementOf(const AActor* Avatar)
	{
		const ACharacter* Enemy = Cast<ACharacter>(Avatar);
		return IsValid(Enemy) ? Enemy->GetCharacterMovement<UTSCharacterMovementComponent>() : nullptr;
	}
}

UEnemyDashTask::UEnemyDashTask()
{
	bTickingTask = true;
}

UEnemyDashTask* UEnemyDashTask::DashAndWait(UGameplayAbility* OwningAbility, const FEnemyDash Dash)
{
	UEnemyDashTask* Task = NewAbilityTask<UEnemyDashTask>(OwningAbility);
	Task->Dash = Dash;
	return Task;
}

void UEnemyDashTask::Activate()
{
	UTSCharacterMovementComponent* Movement = EnemyDashTaskPrivate::MovementOf(GetAvatarActor());
	if (!Movement)
	{
		EndTask();
		return;
	}
	bDashing = true;
	StartTime = GetWorld()->GetTimeSeconds();
	ModeBefore = Movement->MovementMode;
	Movement->SetMovementMode(MOVE_Flying);
	Movement->MaxFlySpeed = FMath::Max(Movement->MaxFlySpeed, Dash.Speed);
	Movement->SetOwnVelocity(GetVelocity(GetAvatarActor()->GetActorLocation()));
}

FVector UEnemyDashTask::GetVelocity(const FVector& Location) const
{
	const float Passed = static_cast<float>(GetWorld()->GetTimeSeconds() - StartTime);
	const float Gathered = Dash.AccelerationTime > 0.f ? FMath::Min(1.f, Passed / Dash.AccelerationTime) : 1.f;
	// Even braking: the speed goes with the root of the way left.
	const float Left = static_cast<float>(FVector::Dist(Location, Dash.Goal));
	const float Kept = Dash.BrakeDistance > 0.f ? FMath::Min(1.f, FMath::Sqrt(Left / Dash.BrakeDistance)) : 1.f;
	return Dash.Direction * Dash.Speed * FMath::Min(Gathered, Kept);
}

void UEnemyDashTask::TickTask(const float DeltaTime)
{
	Super::TickTask(DeltaTime);
	UTSCharacterMovementComponent* Movement = EnemyDashTaskPrivate::MovementOf(GetAvatarActor());
	if (!bDashing || !Movement)
	{
		return;
	}
	if (!IsOver(GetAvatarActor()->GetActorLocation()))
	{
		Movement->SetOwnVelocity(GetVelocity(GetAvatarActor()->GetActorLocation()));
		return;
	}
	Finish();
}

void UEnemyDashTask::Finish()
{
	StopDash();
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		OnFinished.Broadcast();
	}
	EndTask();
}

bool UEnemyDashTask::IsOver(const FVector& Location) const
{
	const bool bContact = IsValid(Dash.Contact) && FVector::Dist(Location, Dash.Contact->GetActorLocation()) <= Dash.ContactDistance;
	return bContact || FVector::Dist(Location, Dash.Goal) <= Dash.GoalReach || GetWorld()->GetTimeSeconds() >= StartTime + Dash.Duration;
}

void UEnemyDashTask::StopDash()
{
	UTSCharacterMovementComponent* Movement = bDashing ? EnemyDashTaskPrivate::MovementOf(GetAvatarActor()) : nullptr;
	bDashing = false;
	if (Movement && Movement->MovementMode == MOVE_Flying) // a dead enemy's movement is off already
	{
		Movement->SetOwnVelocity(FVector::ZeroVector);
		Movement->SetMovementMode(ModeBefore);
	}
}

void UEnemyDashTask::OnDestroy(const bool bInOwnerFinished)
{
	StopDash();
	Super::OnDestroy(bInOwnerFinished);
}
