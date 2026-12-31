#include "ItemAbilities/DodgeEnemies.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ItemAbilities/DodgePath.h"

namespace DodgeEnemiesLocal
{
	TOptional<DodgePath::FSpan> FindSpan(const ACharacter& Dodger, const FVector& From, const ACharacter& Enemy, const FVector& Direction)
	{
		const UCapsuleComponent* Own = Dodger.GetCapsuleComponent();
		const UCapsuleComponent* Other = Enemy.GetCapsuleComponent();
		return DodgePath::FindSpan(Enemy.GetActorLocation() - From, Direction, Own->GetScaledCapsuleRadius() + Other->GetScaledCapsuleRadius(),
			Own->GetScaledCapsuleHalfHeight() + Other->GetScaledCapsuleHalfHeight());
	}

	/** How far along Direction, up to Length, no wall stands in the way; slopes one can walk on and steps are no walls. */
	double FindRoom(const ACharacter& Dodger, const FVector& Direction, const double Length, const TArray<TWeakObjectPtr<ACharacter>>& Ignored)
	{
		const UCapsuleComponent* Capsule = Dodger.GetCapsuleComponent();
		const UCharacterMovementComponent* Movement = Dodger.GetCharacterMovement();
		const float Step = Movement->MaxStepHeight;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(DodgeRoom), false, &Dodger);
		for (const TWeakObjectPtr<ACharacter>& Enemy : Ignored)
		{
			Query.AddIgnoredActor(Enemy.Get());
		}
		const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),
			FMath::Max(Capsule->GetScaledCapsuleHalfHeight() - Step / 2.f, Capsule->GetScaledCapsuleRadius()));
		const FCollisionResponseParams Responses(Capsule->GetCollisionResponseToChannels());
		FVector At = Dodger.GetActorLocation() + FVector(0.0, 0.0, Step / 2.0); // the feet are a step higher
		FVector Way = Direction;
		double Done = 0.0;
		for (int32 Turn = 0; Turn < Movement->MaxSimulationIterations && Done < Length; ++Turn)
		{
			FHitResult Hit;
			const FVector To = At + Way * (Length - Done); // Way goes one along Direction
			if (!Dodger.GetWorld()->SweepSingleByChannel(Hit, At, To, FQuat::Identity, Capsule->GetCollisionObjectType(), Shape, Query, Responses))
			{
				return Length;
			}
			Done += Hit.Time * (Length - Done);
			if (Hit.bStartPenetrating || !Movement->IsWalkable(Hit))
			{
				return Done;
			}
			At = Hit.Location;
			Way = Direction - FVector::UpVector * ((Direction | Hit.ImpactNormal) / Hit.ImpactNormal.Z); // up the slope
		}
		return Done;
	}
}

bool FDodgeEnemies::IsEnemy(const AActor* Actor)
{
	const ACharacter* Character = Cast<ACharacter>(Actor);
	return Character && !Character->IsPlayerControlled() && Character->GetCapsuleComponent()->IsQueryCollisionEnabled(); // the dead have none
}

double FDodgeEnemies::Start(ACharacter& Dodger, const FVector& Direction, const double Wanted)
{
	TArray<DodgePath::FSpan> Spans;
	double Farthest = Wanted;
	for (ACharacter* Enemy : TActorRange<ACharacter>(Dodger.GetWorld()))
	{
		if (Enemy == &Dodger || !IsEnemy(Enemy))
		{
			continue;
		}
		// All of them: an enemy may walk into the way.
		Dodger.MoveIgnoreActorAdd(Enemy);
		Enemy->MoveIgnoreActorAdd(&Dodger);
		Ignored.Add(Enemy);
		if (const TOptional<DodgePath::FSpan> Span = DodgeEnemiesLocal::FindSpan(Dodger, Dodger.GetActorLocation(), *Enemy, Direction))
		{
			Spans.Add(*Span);
			Farthest = FMath::Max(Farthest, Span->Exit);
		}
	}
	NotPassed = Ignored;
	return Spans.IsEmpty() ? Wanted
		: DodgePath::FindEnd(Spans, Wanted, DodgeEnemiesLocal::FindRoom(Dodger, Direction, Farthest, Ignored));
}

void FDodgeEnemies::Stop(ACharacter& Dodger)
{
	for (const TWeakObjectPtr<ACharacter>& Enemy : Ignored)
	{
		if (Enemy.IsValid())
		{
			Dodger.MoveIgnoreActorRemove(Enemy.Get());
			Enemy->MoveIgnoreActorRemove(&Dodger);
		}
	}
	Ignored.Reset();
	NotPassed.Reset();
}

TArray<FDodgeEnemies::FPassed> FDodgeEnemies::TakePassed(const ACharacter& Dodger, const FVector& Old, const FVector& Direction)
{
	TArray<FPassed> Passed;
	const FVector Now = Dodger.GetActorLocation();
	for (int32 Index = NotPassed.Num() - 1; Index >= 0; --Index)
	{
		ACharacter* Enemy = NotPassed[Index].Get();
		const double Along = Enemy ? (Enemy->GetActorLocation() - Old) | Direction : 0.0;
		if (Enemy && Along > 0.0 && Along <= ((Now - Old) | Direction) && DodgeEnemiesLocal::FindSpan(Dodger, Old, *Enemy, Direction))
		{
			Passed.Add({ Enemy, FMath::ClosestPointOnSegment(Enemy->GetActorLocation(), Old, Now) });
			NotPassed.RemoveAt(Index);
		}
	}
	Passed.Sort([&Direction](const FPassed& A, const FPassed& B) { return (A.Location | Direction) < (B.Location | Direction); });
	return Passed;
}
