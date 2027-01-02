#include "Enemies/Abilities/EnemyLungeAbility.h"

#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyLunger.h"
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

AEnemyLunger* UEnemyLungeAbility::GetLunger() const
{
	return Cast<AEnemyLunger>(GetEnemy());
}

bool UEnemyLungeAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	const AEnemyLunger* Lunger = Cast<AEnemyLunger>(&Enemy);
	const bool bArriving = Lunger && Lunger->GetMeleeState() == EEnemyMeleeState::Arrive;
	return InTarget && InTarget->IsA<APawn>() && !Enemy.IsDead() && !bArriving && FVector::Dist2D(Enemy.GetActorLocation(), InTarget->GetActorLocation()) <= Range
		&& IsWayFree(Enemy, *InTarget);
}

void UEnemyLungeAbility::Crouch()
{
	AEnemyLunger* Lunger = GetLunger();
	if (!Lunger)
	{
		return;
	}
	Lunger->SetMeleeState(EEnemyMeleeState::WindUp, WindUpTime);
	const FVector ToTarget = GetTarget() ? EnemyLungeAbilityPrivate::Flat(GetTarget()->GetActorLocation() - Lunger->GetActorLocation()) : FVector::ZeroVector;
	if (!ToTarget.IsNearlyZero())
	{
		Lunger->SetActorRotation(ToTarget.Rotation());
	}
}

FEnemyDash UEnemyLungeAbility::AimLunge()
{
	FEnemyDash Lunge;
	AEnemyLunger* Lunger = GetLunger();
	if (!Lunger)
	{
		return Lunge;
	}
	const FVector From = Lunger->GetActorLocation();
	const FVector Aim = GetTarget() ? GetTarget()->GetActorLocation() : From + Lunger->GetActorForwardVector() * Range;
	const FVector ToGoal = EnemyLungeAbilityPrivate::Flat(Aim - From);
	LungeDirection = ToGoal.IsNearlyZero() ? Lunger->GetActorForwardVector() : ToGoal.GetSafeNormal();
	Lunger->SetActorRotation(LungeDirection.Rotation());
	Lunger->SetMeleeState(EEnemyMeleeState::Lunge, MaxLungeTime);
	Lunge.Direction = LungeDirection;
	Lunge.Speed = LungeSpeed;
	Lunge.Goal = From + ToGoal;
	Lunge.GoalReach = LungeStopShare * BiteReach;
	Lunge.Duration = FMath::Clamp(FMath::Max(ToGoal.Size() - Lunge.GoalReach, 0.f) / LungeSpeed, MinLungeTime, MaxLungeTime);
	return Lunge;
}

void UEnemyLungeAbility::Bite()
{
	AEnemyLunger* Lunger = GetLunger();
	if (!Lunger)
	{
		return;
	}
	Lunger->SetMeleeState(EEnemyMeleeState::Recover, RecoverTime);
	if (AActor* Bitten = FindBitten(*Lunger))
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
	if (AEnemyLunger* Lunger = Cast<AEnemyLunger>(&Enemy))
	{
		Lunger->SetMeleeState(EEnemyMeleeState::Idle, 0.f);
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
