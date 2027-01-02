#include "Enemies/Abilities/EnemyGripAbility.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Blood/BloodPuddleSubsystem.h"
#include "Enemies/Abilities/GrippedEffect.h"
#include "Enemies/EnemyPrey.h"
#include "Enemies/Types/EnemyLunger.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Misc/DataValidation.h"
#include "Recycling/CargoComponent.h"
#include "Recycling/GivenBonesSubsystem.h"
#include "Recycling/RecyclingTags.h"

namespace EnemyGripAbilityPrivate
{
	/** Players; office workers once robots attack them (ServiceRobots R17d). */
	APawn* AsHuman(AActor* Actor)
	{
		APawn* Pawn = Cast<APawn>(Actor);
		return Pawn && EnemyPrey::FindLiving(*Pawn->GetWorld()).Contains(Pawn) ? Pawn : nullptr;
	}
}

void UEnemyGripAbility::OnStarted(AEnemyCharacter& Enemy)
{
	Super::OnStarted(Enemy);
	Step = EStep::None;
}

AActor* UEnemyGripAbility::FindBitten(const AEnemyCharacter& Enemy) const
{
	const FVector From = Enemy.GetActorLocation();
	AActor* Nearest = nullptr;
	double NearestDistance = TNumericLimits<double>::Max();
	for (ACharacter* Other : TActorRange<ACharacter>(Enemy.GetWorld()))
	{
		const AEnemyCharacter* OtherEnemy = Cast<AEnemyCharacter>(Other);
		if (Other == &Enemy || (OtherEnemy && OtherEnemy->IsDead()))
		{
			continue;
		}
		// Big ones are bitten into the side that is turned to the robot, a human has to be as close as the lunge wants.
		const double Radius = OtherEnemy ? Other->GetSimpleCollisionRadius() : 0.0;
		const FVector Side = Other->GetActorLocation() + Radius * (From - Other->GetActorLocation()).GetSafeNormal2D();
		const double Distance = FVector::Dist2D(From, Side);
		if (Distance < NearestDistance && IsBeforeJaws(Enemy, Side) && IsWayFree(Enemy, *Other))
		{
			Nearest = Other;
			NearestDistance = Distance;
		}
	}
	return Nearest;
}

void UEnemyGripAbility::Bite()
{
	const AEnemyCharacter* Enemy = GetEnemy();
	APawn* Human = Enemy ? EnemyGripAbilityPrivate::AsHuman(FindBitten(*Enemy)) : nullptr;
	if (Human)
	{
		Grip(*Human);
	}
	else
	{
		Super::Bite();
	}
}

void UEnemyGripAbility::Grip(APawn& Human)
{
	Step = EStep::Holding;
	Elapsed = 0.f;
	Dealt = 0.f;
	Victim = &Human;
	if (UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(&Human))
	{
		Hold = Asc->ApplyGameplayEffectToSelf(GetDefault<UGrippedEffect>(), 1.f, Asc->MakeEffectContext());
	}
	GetLunger()->SetMeleeState(EEnemyMeleeState::Grip, GripTime);
}

bool UEnemyGripAbility::IsHeld(const AEnemyCharacter& Enemy) const
{
	const APawn* Human = EnemyGripAbilityPrivate::AsHuman(Victim.Get());
	return Human && FVector::Dist2D(Human->GetActorLocation(), Enemy.GetActorLocation()) < LoseReach;
}

void UEnemyGripAbility::TickUse(AEnemyCharacter& Enemy, const float DeltaSeconds)
{
	Super::TickUse(Enemy, DeltaSeconds);
	Elapsed += DeltaSeconds;
	switch (Step)
	{
	case EStep::None:
		break;
	case EStep::Holding:
		if (!IsHeld(Enemy))
		{
			LetGo();
			break;
		}
		if (Elapsed >= GripTime && GetLunger()->GetMeleeState() == EEnemyMeleeState::Grip)
		{
			GetLunger()->SetMeleeState(EEnemyMeleeState::Grind, GrindTime - GripTime);
		}
		Grind();
		if (Elapsed >= GrindTime)
		{
			TakeBone(Enemy);
			LetGo();
		}
		break;
	case EStep::LetGo:
		if (Elapsed >= RecoverTime)
		{
			K2_EndAbility();
		}
		break;
	}
}

void UEnemyGripAbility::Grind()
{
	// Whole parts, so that they are the same at any frame rate; the end brings the rest.
	const float Ground = Elapsed < GrindTime ? FMath::FloorToFloat(Elapsed / DamageInterval) * DamageInterval : GrindTime;
	const float Due = Ground / GrindTime * BiteDamage - Dealt;
	if (Due > UE_KINDA_SMALL_NUMBER)
	{
		Dealt += Due;
		Hurt(*Victim, Due);
	}
}

void UEnemyGripAbility::TakeBone(const AEnemyCharacter& Enemy) const
{
	const APawn* Human = Victim.Get();
	if (!Human)
	{
		return;
	}
	UWorld& World = *Enemy.GetWorld();
	World.GetSubsystem<UBloodPuddleSubsystem>()->Spill(Human->GetActorLocation(), SpilledBlood);
	UGivenBonesSubsystem& Bones = *World.GetSubsystem<UGivenBonesSubsystem>();
	UCargoComponent* Cargo = Enemy.FindComponentByClass<UCargoComponent>();
	if (Cargo && Cargo->GetRoom() >= 1.f && Bones.HasBone(*Human))
	{
		Cargo->Add(RecyclingTags::Cargo_Bone, 1.f);
		Bones.TakeBone(*Human);
	}
}

void UEnemyGripAbility::LetGo()
{
	Release();
	Step = EStep::LetGo;
	Elapsed = 0.f;
	GetLunger()->SetMeleeState(EEnemyMeleeState::LetGo, RecoverTime);
}

void UEnemyGripAbility::Release()
{
	UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Victim.Get());
	if (Asc && Hold.IsValid())
	{
		Asc->RemoveActiveGameplayEffect(Hold);
	}
	Hold.Invalidate();
	Victim.Reset();
}

void UEnemyGripAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	Release();
	Step = EStep::None;
	Super::OnEnded(Enemy, bBroken);
}

#if WITH_EDITOR
EDataValidationResult UEnemyGripAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (GripTime <= 0.f || GrindTime <= GripTime || DamageInterval <= 0.f)
	{
		Context.AddError(INVTEXT("Grinding takes no time: Grip Time, a longer Grind Time, Damage Interval."));
	}
	if (LoseReach <= BiteReach)
	{
		Context.AddError(INVTEXT("It loses whom it has just caught: Lose Reach is to be more than Bite Reach."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
