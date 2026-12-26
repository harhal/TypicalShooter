#include "Enemies/Abilities/EnemyDashTask.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace EnemyDashTaskPrivate
{
	UCharacterMovementComponent* MovementOf(const AActor* Avatar)
	{
		const ACharacter* Enemy = Cast<ACharacter>(Avatar);
		return IsValid(Enemy) ? Enemy->GetCharacterMovement() : nullptr;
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
	UCharacterMovementComponent* Movement = EnemyDashTaskPrivate::MovementOf(GetAvatarActor());
	if (!Movement)
	{
		EndTask();
		return;
	}
	bDashing = true;
	EndTime = GetWorld()->GetTimeSeconds() + Dash.Duration;
	ModeBefore = Movement->MovementMode;
	Movement->SetMovementMode(MOVE_Flying);
	Movement->MaxFlySpeed = FMath::Max(Movement->MaxFlySpeed, Dash.Speed);
	Movement->Velocity = Dash.Direction * Dash.Speed;
}

void UEnemyDashTask::TickTask(const float DeltaTime)
{
	Super::TickTask(DeltaTime);
	UCharacterMovementComponent* Movement = EnemyDashTaskPrivate::MovementOf(GetAvatarActor());
	if (!bDashing || !Movement)
	{
		return;
	}
	if (!IsOver(GetAvatarActor()->GetActorLocation()))
	{
		Movement->Velocity = Dash.Direction * Dash.Speed;
		return;
	}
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
	return bContact || FVector::Dist(Location, Dash.Goal) <= Dash.GoalReach || GetWorld()->GetTimeSeconds() >= EndTime;
}

void UEnemyDashTask::StopDash()
{
	UCharacterMovementComponent* Movement = bDashing ? EnemyDashTaskPrivate::MovementOf(GetAvatarActor()) : nullptr;
	bDashing = false;
	if (Movement && Movement->MovementMode == MOVE_Flying) // a dead enemy's movement is off already
	{
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(ModeBefore);
	}
}

void UEnemyDashTask::OnDestroy(const bool bInOwnerFinished)
{
	StopDash();
	Super::OnDestroy(bInOwnerFinished);
}
