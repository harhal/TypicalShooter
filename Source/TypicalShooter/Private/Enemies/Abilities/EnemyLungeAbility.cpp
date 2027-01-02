#include "Enemies/Abilities/EnemyLungeAbility.h"

#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemyMeleeBite.h"
#include "Engine/HitResult.h"
#include "Misc/DataValidation.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"

namespace EnemyLungeAbilityPrivate
{
	FVector Flat(const FVector& Vector)
	{
		return FVector(Vector.X, Vector.Y, 0.0);
	}
}

AEnemyCyberDog* UEnemyLungeAbility::GetDog() const
{
	return Cast<AEnemyCyberDog>(GetEnemy());
}

bool UEnemyLungeAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	const AEnemyCyberDog* Dog = Cast<AEnemyCyberDog>(&Enemy);
	const bool bArriving = Dog && Dog->GetMeleeState() == EEnemyMeleeState::Arrive;
	return InTarget && InTarget->IsA<APawn>() && !Enemy.IsDead() && !bArriving && FVector::Dist2D(Enemy.GetActorLocation(), InTarget->GetActorLocation()) <= Range
		&& IsWayFree(Enemy, *InTarget);
}

void UEnemyLungeAbility::Crouch()
{
	AEnemyCyberDog* Dog = GetDog();
	if (!Dog)
	{
		return;
	}
	Dog->SetMeleeState(EEnemyMeleeState::WindUp, WindUpTime);
	const FVector ToTarget = GetTarget() ? EnemyLungeAbilityPrivate::Flat(GetTarget()->GetActorLocation() - Dog->GetActorLocation()) : FVector::ZeroVector;
	if (!ToTarget.IsNearlyZero())
	{
		Dog->SetActorRotation(ToTarget.Rotation());
	}
}

FEnemyDash UEnemyLungeAbility::AimLunge()
{
	FEnemyDash Lunge;
	AEnemyCyberDog* Dog = GetDog();
	if (!Dog)
	{
		return Lunge;
	}
	const FVector From = Dog->GetActorLocation();
	const FVector Aim = GetTarget() ? GetTarget()->GetActorLocation() : From + Dog->GetActorForwardVector() * Range;
	const FVector ToGoal = EnemyLungeAbilityPrivate::Flat(Aim - From);
	LungeDirection = ToGoal.IsNearlyZero() ? Dog->GetActorForwardVector() : ToGoal.GetSafeNormal();
	Dog->SetActorRotation(LungeDirection.Rotation());
	Dog->SetMeleeState(EEnemyMeleeState::Lunge, MaxLungeTime);
	Lunge.Direction = LungeDirection;
	Lunge.Speed = LungeSpeed;
	Lunge.Goal = From + ToGoal;
	Lunge.GoalReach = LungeStopShare * BiteReach;
	Lunge.Duration = FMath::Clamp(FMath::Max(ToGoal.Size() - Lunge.GoalReach, 0.f) / LungeSpeed, MinLungeTime, MaxLungeTime);
	return Lunge;
}

void UEnemyLungeAbility::Bite()
{
	AEnemyCyberDog* Dog = GetDog();
	if (!Dog)
	{
		return;
	}
	Dog->SetMeleeState(EEnemyMeleeState::Recover, RecoverTime);
	if (AActor* Bitten = FindBitten(*Dog))
	{
		Hurt(*Bitten, BiteDamage);
	}
}

AActor* UEnemyLungeAbility::FindBitten(const AEnemyCharacter& Enemy) const
{
	AActor* Wanted = GetTarget();
	return Wanted && IsBeforeJaws(Enemy, Wanted->GetActorLocation()) ? Wanted : nullptr;
}

bool UEnemyLungeAbility::IsBeforeJaws(const AEnemyCharacter& Enemy, const FVector& Place) const
{
	return EnemyMeleeBite::CanBite(Enemy.GetActorLocation(), LungeDirection, Place, BiteReach, BiteHalfAngle);
}

void UEnemyLungeAbility::Hurt(AActor& Bitten, const float Damage) const
{
	AEnemyCharacter* Enemy = GetEnemy();
	if (IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(&Bitten))
	{
		FShotDamage Shot;
		Shot.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(Enemy->GetEnemyLevel()));
		Shot.Instigator = Enemy;
		Receiver->ReceiveShotDamage(Shot, FHitResult());
	}
}

void UEnemyLungeAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	if (AEnemyCyberDog* Dog = Cast<AEnemyCyberDog>(&Enemy))
	{
		Dog->SetMeleeState(EEnemyMeleeState::Idle, 0.f);
	}
	Super::OnEnded(Enemy, bBroken);
}

#if WITH_EDITOR
EDataValidationResult UEnemyLungeAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (Range <= 0.f || LungeSpeed <= 0.f || MaxLungeTime <= 0.f)
	{
		Context.AddError(INVTEXT("The lunge goes nowhere: Range, Lunge Speed, Max Lunge Time."));
	}
	if (BiteReach <= 0.f || BiteHalfAngle <= 0.f || BiteDamage <= 0.f)
	{
		Context.AddError(INVTEXT("The bite does nothing: Bite Reach, Bite Half Angle, Bite Damage."));
	}
	if (WindUpTime <= 0.f || RecoverTime <= 0.f)
	{
		Context.AddError(INVTEXT("The player cannot answer the lunge: Wind Up Time, Recover Time."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
