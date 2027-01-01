#include "Enemies/Abilities/EnemyDashAbility.h"

#include "Enemies/Types/EnemyImpDrone.h"
#include "Misc/DataValidation.h"
#include "Movement/TSCharacterMovementComponent.h"

AEnemyImpDrone* UEnemyDashAbility::GetDrone() const
{
	return Cast<AEnemyImpDrone>(GetEnemy());
}

bool UEnemyDashAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	const AEnemyImpDrone* Drone = Cast<AEnemyImpDrone>(&Enemy);
	return Drone && !Drone->IsDead() && InTarget && Drone->GetMode() == EImpDroneMode::Active
		&& FVector::Dist(Drone->GetActorLocation(), InTarget->GetActorLocation()) <= Range && IsWayFree(Enemy, *InTarget);
}

void UEnemyDashAbility::OnStarted(AEnemyCharacter& Enemy)
{
	Super::OnStarted(Enemy);
	bDashing = false;
}

void UEnemyDashAbility::Hover()
{
	if (AEnemyImpDrone* Drone = GetDrone())
	{
		Drone->SetMode(EImpDroneMode::Dash);
	}
}

FEnemyDash UEnemyDashAbility::AimDash()
{
	FEnemyDash Dash;
	AEnemyImpDrone* Drone = GetDrone();
	if (!Drone)
	{
		return Dash;
	}
	SetCanBeCanceled(false);
	bDashing = true;
	const FVector From = Drone->GetActorLocation();
	Dash.Goal = GetTarget() ? GetTarget()->GetActorLocation() : From + Drone->GetActorForwardVector() * Range;
	const FVector ToGoal = Dash.Goal - From;
	Dash.Direction = ToGoal.IsNearlyZero() ? Drone->GetActorForwardVector() : ToGoal.GetSafeNormal();
	Dash.Speed = DashSpeed;
	Dash.Duration = FMath::Clamp(ToGoal.Size() / DashSpeed, MinDashTime, MaxDashTime);
	Dash.GoalReach = GoalReach;
	Dash.Contact = GetTarget();
	Dash.ContactDistance = ContactDistance;
	Drone->SetActorRotation(FRotator(0.f, Dash.Direction.Rotation().Yaw, 0.f));
	return Dash;
}

void UEnemyDashAbility::LightFuse()
{
	bDashing = false;
	if (AEnemyImpDrone* Drone = GetDrone())
	{
		Drone->LightFuse(FuseTime);
	}
}

void UEnemyDashAbility::TickUse(AEnemyCharacter& Enemy, const float DeltaSeconds)
{
	if (!bDashing)
	{
		Enemy.GetCharacterMovement<UTSCharacterMovementComponent>()->SetOwnVelocity(FVector::ZeroVector); // hangs in the air: hovering, or the fuse burns
	}
}

void UEnemyDashAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	AEnemyImpDrone* Drone = Cast<AEnemyImpDrone>(&Enemy);
	if (Drone && !Drone->IsDead())
	{
		Drone->SetMode(EImpDroneMode::Active); // called off: it flies on
	}
	Super::OnEnded(Enemy, bBroken);
}

#if WITH_EDITOR
EDataValidationResult UEnemyDashAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (Range <= 0.f || DashSpeed <= 0.f || MaxDashTime <= 0.f || ContactDistance <= 0.f)
	{
		Context.AddError(INVTEXT("The dash goes nowhere: Range, Dash Speed, Max Dash Time, Contact Distance."));
	}
	if (DashWindUp <= 0.f || FuseTime <= 0.f)
	{
		Context.AddError(INVTEXT("The player cannot answer the dash: Dash Wind Up, Fuse Time."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
