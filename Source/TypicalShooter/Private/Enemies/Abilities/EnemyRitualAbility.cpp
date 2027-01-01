#include "Enemies/Abilities/EnemyRitualAbility.h"

#include "Components/CapsuleComponent.h"
#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyMaterializationComponent.h"
#include "Enemies/Types/EnemyHazardZone.h"
#include "Engine/World.h"
#include "Misc/DataValidation.h"
#include "TypicalShooter.h"

namespace EnemyRitualAbility
{
	bool IsAlive(const TWeakObjectPtr<AEnemyCharacter>& Minion)
	{
		return Minion.IsValid() && !Minion->IsDead();
	}
}

int32 UEnemyRitualAbility::GetAliveMinions() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AEnemyCharacter>& Minion : Minions)
	{
		Count += EnemyRitualAbility::IsAlive(Minion) ? 1 : 0;
	}
	return Count;
}

bool UEnemyRitualAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	return MinionClass && GetAliveMinions() < MaxMinions && Super::CanReach(Enemy, InTarget);
}

FVector UEnemyRitualAbility::GetFloor() const
{
	const AEnemyCharacter* Enemy = GetEnemy();
	return Enemy ? Enemy->GetActorLocation() - FVector(0.f, 0.f, Enemy->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()) : FVector::ZeroVector;
}

void UEnemyRitualAbility::ShowCircle()
{
	AEnemyCharacter* Enemy = GetEnemy();
	if (!Enemy || !CircleClass)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.Owner = Enemy;
	// A hazard zone that only marks: it never burns.
	if (AEnemyHazardZone* NewCircle = Enemy->GetWorld()->SpawnActor<AEnemyHazardZone>(CircleClass, GetFloor(), FRotator::ZeroRotator, Params))
	{
		NewCircle->Arm(SummonRadius, RitualTime, 0.f, 0.f, Enemy);
		Circle = NewCircle;
	}
}

int32 UEnemyRitualAbility::Summon()
{
	AEnemyCharacter* Enemy = GetEnemy();
	if (!Enemy || Enemy->IsDead() || !MinionClass)
	{
		return 0;
	}
	Minions.RemoveAll([](const TWeakObjectPtr<AEnemyCharacter>& Minion) { return !EnemyRitualAbility::IsAlive(Minion); });
	const int32 Count = FMath::Min(SummonCount, MaxMinions - Minions.Num());
	int32 Summoned = 0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (AEnemyCharacter* Minion = SummonOne(*Enemy, Index, Count))
		{
			Minions.Add(Minion);
			++Summoned;
			Enemy->GetSummonedDelegate().Broadcast(Enemy, Minion);
		}
	}
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: summoned %d"), *Enemy->GetName(), Summoned);
	return Summoned;
}

AEnemyCharacter* UEnemyRitualAbility::SummonOne(AEnemyCharacter& Enemy, const int32 Index, const int32 Count) const
{
	const AEnemyCharacter* Defaults = MinionClass.GetDefaultObject();
	const float Yaw = Enemy.GetActorRotation().Yaw + (2 * Index + 1) * 180.f / FMath::Max(Count, 1);
	const float Lift = Defaults->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + GetDefault<UEnemyCoordinationSettings>()->Placement.SpawnLift;
	const FVector Location = GetFloor() + FRotator(0.f, Yaw, 0.f).Vector() * SummonRadius * RingShare + FVector(0.f, 0.f, Lift);
	const FTransform Transform(FRotator(0.f, Yaw, 0.f), Location);
	// Deferred: its level before its BeginPlay; moved aside if the spot is taken.
	AEnemyCharacter* Minion = Enemy.GetWorld()->SpawnActorDeferred<AEnemyCharacter>(MinionClass, Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Minion)
	{
		return nullptr;
	}
	Minion->SetEnemyLevel(Enemy.GetEnemyLevel());
	Minion->GetMaterialization()->Appear();
	Minion->FinishSpawning(Transform);
	if (Minion->IsDead())
	{
		return nullptr;
	}
	Minion->ArriveSummoned();
	return Minion;
}

void UEnemyRitualAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	if (AEnemyHazardZone* Shown = Circle.Get())
	{
		Shown->Destroy();
	}
	Circle.Reset();
	Super::OnEnded(Enemy, bBroken);
}

#if WITH_EDITOR
EDataValidationResult UEnemyRitualAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (!MinionClass || SummonCount <= 0 || MaxMinions <= 0)
	{
		Context.AddError(INVTEXT("The ritual summons nobody: Minion Class, Summon Count, Max Minions."));
	}
	if (RitualTime <= 0.f || SummonRadius <= 0.f || !CircleClass)
	{
		Context.AddError(INVTEXT("The ritual cannot be seen: Ritual Time, Summon Radius, Circle Class."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
