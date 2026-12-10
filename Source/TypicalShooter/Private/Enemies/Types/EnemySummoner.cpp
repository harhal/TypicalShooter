#include "Enemies/Types/EnemySummoner.h"

#include "Components/CapsuleComponent.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemyHazardZone.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/AttackGameplayAbility.h"
#include "TypicalShooter.h"

namespace EnemySummonerTuning
{
	/** Minions appear on a ring at this share of SummonRadius, spread evenly. */
	constexpr float RingShare = 0.8f;
}

AEnemySummoner::AEnemySummoner()
{
	GetLook()->Look = EnemyLooks::Summoner();
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	MinionClass = AEnemyCyberDog::StaticClass();
	AllowedRoles = {EEnemyRole::Cover};
	CoverUse.Cover = EEnemyCoverUse::Always;
	AttackAbility = nullptr; // it summons, it does not shoot
	AttackStats.Reset();
}

int32 AEnemySummoner::GetAliveMinions() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AEnemyCharacter>& Minion : Minions)
	{
		Count += Minion.IsValid() && !Minion->IsDead() ? 1 : 0;
	}
	return Count;
}

bool AEnemySummoner::CanAttack(const AActor* Target) const
{
	return Target && !IsDead() && MinionClass && GetAliveMinions() < MaxMinions
		&& FVector::Dist(GetActorLocation(), Target->GetActorLocation()) <= SummonRange;
}

void AEnemySummoner::UpdateAttack(const AActor* Target, const bool bMayAttack)
{
	if (!bRitual && bMayAttack && GetWorld()->GetTimeSeconds() >= NextRitualTime && CanAttack(Target))
	{
		StartRitual();
	}
}

void AEnemySummoner::StopAttack()
{
	if (bRitual)
	{
		Telegraph->Cancel();
		EndRitual();
		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: ritual broken"), *GetName());
	}
}

void AEnemySummoner::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Telegraph->GetFinishedDelegate().AddUObject(this, &AEnemySummoner::HandleTelegraphFinished);
	}
}

void AEnemySummoner::StartRitual()
{
	bRitual = true;
	GetCharacterMovement()->StopMovementImmediately();
	const FVector Floor = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	// The circle: a hazard zone that only marks (it never burns) and is gone at the end.
	FActorSpawnParameters Params;
	Params.Owner = this;
	if (AEnemyHazardZone* NewCircle = GetWorld()->SpawnActor<AEnemyHazardZone>(Floor, FRotator::ZeroRotator, Params))
	{
		NewCircle->Arm(SummonRadius, RitualTime, 0.f, 0.f, this);
		Circle = NewCircle;
	}
	Telegraph->Start(EEnemyTelegraphKind::Ritual, RitualTime, Floor);
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: ritual started"), *GetName());
}

void AEnemySummoner::EndRitual()
{
	bRitual = false;
	NextRitualTime = GetWorld()->GetTimeSeconds() + RitualCooldown;
	if (AEnemyHazardZone* Pending = Circle.Get())
	{
		Pending->Destroy();
	}
	Circle.Reset();
}

void AEnemySummoner::HandleTelegraphFinished(const EEnemyTelegraphKind Kind)
{
	if (Kind == EEnemyTelegraphKind::Ritual && bRitual && !IsDead())
	{
		EndRitual();
		Summon();
	}
}

void AEnemySummoner::Summon()
{
	Minions.RemoveAll([](const TWeakObjectPtr<AEnemyCharacter>& Minion) { return !Minion.IsValid() || Minion->IsDead(); });
	const int32 Count = FMath::Min(SummonCount, MaxMinions - Minions.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (AEnemyCharacter* Minion = SummonOne(Index, Count))
		{
			Minions.Add(Minion);
			GetSummonedDelegate().Broadcast(this, Minion);
		}
	}
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: summoned %d"), *GetName(), Count);
}

AEnemyCharacter* AEnemySummoner::SummonOne(const int32 Index, const int32 Count)
{
	const AEnemyCharacter* Defaults = MinionClass.GetDefaultObject();
	const float Yaw = GetActorRotation().Yaw + 360.f * (Index + 0.5f) / FMath::Max(Count, 1);
	const float Lift = Defaults->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
		- GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 5.f;
	const FVector Location = GetActorLocation() + FRotator(0.f, Yaw, 0.f).Vector() * SummonRadius * EnemySummonerTuning::RingShare
		+ FVector(0.f, 0.f, Lift);
	const FTransform Transform(FRotator(0.f, Yaw, 0.f), Location);
	// Deferred: its level before its BeginPlay; moved aside if the spot is taken.
	AEnemyCharacter* Minion = GetWorld()->SpawnActorDeferred<AEnemyCharacter>(MinionClass, Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Minion)
	{
		return nullptr;
	}
	Minion->SetEnemyLevel(GetEnemyLevel());
	Minion->FinishSpawning(Transform);
	return Minion->IsDead() ? nullptr : Minion;
}
