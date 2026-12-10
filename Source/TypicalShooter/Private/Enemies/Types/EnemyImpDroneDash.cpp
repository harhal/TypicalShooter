// AEnemyImpDrone: the dash (enemy tactics R15) - it hangs in the air for DashWindUp (telegraphed), dashes straight at where
// the target stood, and at contact (or the dash's end) lights the fuse; the fuse's end is the explosion (Explode).

#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TypicalShooter.h"

namespace EnemyImpDroneDashPrivate
{
	/** The dash also ends this close to where the target stood. */
	constexpr float GoalReach = 40.f;
}

void AEnemyImpDrone::StartHover()
{
	DashStage = EDashStage::Hover;
	GetCharacterMovement()->StopMovementImmediately();
	AActor* Target = const_cast<AActor*>(AttackTarget.Get());
	Telegraph->Start(EEnemyTelegraphKind::WindUp, DashWindUp, FVector::ZeroVector, Target);
}

void AEnemyImpDrone::StartDash()
{
	const AActor* Target = AttackTarget.Get();
	DashGoal = Target ? Target->GetActorLocation() : GetActorLocation() + GetActorForwardVector() * DashDistance;
	const FVector ToGoal = DashGoal - GetActorLocation();
	DashDirection = ToGoal.IsNearlyZero() ? GetActorForwardVector() : ToGoal.GetSafeNormal();
	DashEnd = GetWorld()->GetTimeSeconds() + FMath::Clamp(ToGoal.Size() / DashSpeed, 0.05f, MaxDashTime);
	DashStage = EDashStage::Dashing;
	SetActorRotation(FRotator(0.f, DashDirection.Rotation().Yaw, 0.f));
	GetCharacterMovement()->MaxFlySpeed = DashSpeed;
	GetCharacterMovement()->Velocity = DashDirection * DashSpeed;
}

void AEnemyImpDrone::LightFuse()
{
	DashStage = EDashStage::Fuse;
	GetCharacterMovement()->StopMovementImmediately();
	Telegraph->Start(EEnemyTelegraphKind::Fuse, FuseTime);
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: imp drone fuse lit"), *GetName());
}

void AEnemyImpDrone::UpdateDash()
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (DashStage != EDashStage::Dashing)
	{
		Movement->Velocity = FVector::ZeroVector; // hangs in the air: hovering, or the fuse burns
		return;
	}
	const AActor* Target = AttackTarget.Get();
	const bool bContact = Target && FVector::Dist(GetActorLocation(), Target->GetActorLocation()) <= ContactDistance;
	const bool bAtGoal = FVector::Dist(GetActorLocation(), DashGoal) <= EnemyImpDroneDashPrivate::GoalReach;
	if (bContact || bAtGoal || GetWorld()->GetTimeSeconds() >= DashEnd)
	{
		LightFuse();
		return;
	}
	Movement->Velocity = DashDirection * DashSpeed;
}

void AEnemyImpDrone::StopAttack()
{
	if (Mode == EImpDroneMode::Dash && DashStage == EDashStage::Hover)
	{
		Telegraph->Cancel();
		DashStage = EDashStage::None;
		Mode = EImpDroneMode::Active; // the dash is called off; it flies on
		ApplyModeLook();
	}
}
