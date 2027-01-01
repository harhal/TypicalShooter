#include "Enemies/Abilities/EnemyRamAbility.h"

#include "Carry/HandsComponent.h"
#include "Enemies/Abilities/EnemyRamPath.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/EnemyTankComponent.h"
#include "Enemies/Types/EnemyCentaur.h"
#include "GameFramework/Character.h"
#include "Misc/DataValidation.h"
#include "Push/PushableComponent.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"
#include "Shooting/Smashable.h"

namespace EnemyRamAbilityPrivate
{
	FVector FlatTo(const AActor& From, const AActor& To)
	{
		return (To.GetActorLocation() - From.GetActorLocation()) * FVector(1.0, 1.0, 0.0);
	}
}

bool UEnemyRamAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	if (!InTarget || Enemy.IsDead())
	{
		return false;
	}
	const FVector ToTarget = EnemyRamAbilityPrivate::FlatTo(Enemy, *InTarget);
	const double Distance = ToTarget.Size();
	const FVector Way = ToTarget.GetSafeNormal();
	return Distance >= MinRange && Distance <= Range && (Way | Enemy.GetActorForwardVector()) >= FMath::Cos(FMath::DegreesToRadians(FrontHalfAngle))
		&& !FEnemyRamPath::Look(Enemy, Way, Distance, RamWidth).bWall;
}

void UEnemyRamAbility::OnStarted(AEnemyCharacter& Enemy)
{
	Super::OnStarted(Enemy);
	TankDamage = 0.f;
	Step = EStep::None;
	for (UEnemyTankComponent* Tank : TInlineComponentArray<UEnemyTankComponent*>(&Enemy))
	{
		Tank->GetDamagedDelegate().AddUObject(this, &UEnemyRamAbility::HandleTankDamaged);
	}
}

void UEnemyRamAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	Step = EStep::None;
	Show(EEnemyCentaurAct::None);
	for (UEnemyTankComponent* Tank : TInlineComponentArray<UEnemyTankComponent*>(&Enemy))
	{
		Tank->GetDamagedDelegate().RemoveAll(this);
	}
	Super::OnEnded(Enemy, bBroken);
}

void UEnemyRamAbility::HandleTankDamaged(const float Damage)
{
	TankDamage += Damage;
}

void UEnemyRamAbility::Show(const EEnemyCentaurAct Act, const float Duration) const
{
	if (AEnemyCentaur* Centaur = Cast<AEnemyCentaur>(GetEnemy()))
	{
		Centaur->SetAct(Act, Duration);
	}
}

void UEnemyRamAbility::PawGround()
{
	Step = EStep::Pawing;
	Show(EEnemyCentaurAct::Paw, WindUpTime);
}

FEnemyDash UEnemyRamAbility::AimGallop()
{
	FEnemyDash Gallop;
	if (const AEnemyCharacter* Enemy = GetEnemy())
	{
		Step = EStep::Galloping;
		Show(EEnemyCentaurAct::Gallop);
		HoldFacing(true);
		Direction = Enemy->GetActorForwardVector();
		const double Ahead = GetTarget() ? FMath::Max(0.0, EnemyRamAbilityPrivate::FlatTo(*Enemy, *GetTarget()) | Direction) : 0.0;
		Gallop.Direction = Direction;
		Gallop.Speed = GallopSpeed;
		Gallop.Duration = MaxGallopTime;
		Gallop.Goal = Enemy->GetActorLocation() + Direction * (Ahead + Overrun);
		Gallop.GoalReach = HaltReach;
		Gallop.AccelerationTime = AccelerationTime;
		Gallop.BrakeDistance = BrakeDistance;
	}
	return Gallop;
}

void UEnemyRamAbility::Halt()
{
	if (Step == EStep::Galloping)
	{
		Show(EEnemyCentaurAct::Brake);
	}
	Step = EStep::None;
}

void UEnemyRamAbility::TickUse(AEnemyCharacter& Enemy, const float DeltaSeconds)
{
	Super::TickUse(Enemy, DeltaSeconds);
	AEnemyCentaur* Centaur = Cast<AEnemyCentaur>(&Enemy);
	if (!Centaur || Step == EStep::None)
	{
		return;
	}
	if (TankDamage >= TankBreakShare * Enemy.GetHealth()->GetMaxHealth())
	{
		BreakRam(Enemy);
	}
	else if (Step == EStep::Pawing)
	{
		TurnToTarget(Enemy, DeltaSeconds);
	}
	else
	{
		RunInto(*Centaur, DeltaSeconds);
	}
}

void UEnemyRamAbility::BreakRam(const AEnemyCharacter& Enemy)
{
	// The stun ends this use; who cannot be stunned now just stops.
	if (!Enemy.GetPushable()->StunAtOnce())
	{
		Break();
	}
}

void UEnemyRamAbility::TurnToTarget(AEnemyCharacter& Enemy, const float DeltaSeconds) const
{
	const FVector ToTarget = GetTarget() ? EnemyRamAbilityPrivate::FlatTo(Enemy, *GetTarget()) : FVector::ZeroVector;
	if (!ToTarget.IsNearlyZero())
	{
		Enemy.SetActorRotation(FMath::RInterpConstantTo(Enemy.GetActorRotation(), ToTarget.Rotation(), DeltaSeconds, WindUpTurnRate));
	}
}

void UEnemyRamAbility::RunInto(AEnemyCentaur& Centaur, const float DeltaSeconds)
{
	// As far as it gets by the next look: cover is gone before the body is there.
	const FEnemyRamPath Path = FEnemyRamPath::Look(Centaur, Direction, RamReach + GallopSpeed * DeltaSeconds, RamWidth);
	for (AActor* Cover : Path.Smashed)
	{
		CastChecked<ISmashable>(Cover)->Smash();
	}
	if (Path.bWall)
	{
		BreakRam(Centaur);
	}
	else if (Path.Player)
	{
		HitPlayer(Centaur, *Path.Player);
		Halt();
		for (UGameplayTask* Task : TArray<UGameplayTask*>(ActiveTasks))
		{
			if (UEnemyDashTask* Gallop = Cast<UEnemyDashTask>(Task))
			{
				Gallop->Finish();
			}
		}
	}
}

void UEnemyRamAbility::HitPlayer(const AEnemyCentaur& Centaur, APawn& Player)
{
	if (IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(&Player))
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, RamDamage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(Centaur.GetEnemyLevel()));
		Damage.Instigator = GetEnemy();
		Receiver->ReceiveShotDamage(Damage, FHitResult(&Player, nullptr, Player.GetActorLocation(), Direction));
	}
	if (ACharacter* Character = Cast<ACharacter>(&Player))
	{
		if (UHandsComponent* Hands = UHandsComponent::Find(Character))
		{
			Hands->Drop();
		}
		Character->LaunchCharacter(Direction * ThrowSpeed.X + FVector(0.0, 0.0, ThrowSpeed.Y), true, true);
	}
}

#if WITH_EDITOR
EDataValidationResult UEnemyRamAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (Range <= MinRange || FrontHalfAngle <= 0.f)
	{
		Context.AddError(INVTEXT("The ram is never used: Range, Min Range, Front Half Angle."));
	}
	if (GallopSpeed <= 0.f || MaxGallopTime <= 0.f || HaltReach <= 0.f || RamWidth <= 0.f || RamReach <= 0.f)
	{
		Context.AddError(INVTEXT("The gallop goes nowhere or into nothing: Gallop Speed, Max Gallop Time, Halt Reach, Ram Width, Ram Reach."));
	}
	if (RamDamage <= 0.f || ThrowSpeed.IsNearlyZero())
	{
		Context.AddError(INVTEXT("The ram does nothing to a player: Ram Damage, Throw Speed."));
	}
	if (WindUpTime <= 0.f || RecoverTime <= 0.f || TankBreakShare <= 0.f)
	{
		Context.AddError(INVTEXT("The player cannot answer the ram: Wind Up Time, Recover Time, Tank Break Share."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
