#include "Enemies/Abilities/EnemyRamPath.h"

#include "Components/PrimitiveComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/Smashable.h"

namespace EnemyRamPathImpl
{
	/** It stands in the way of a body: not a trigger, nor something loose. */
	bool IsObstacle(const FHitResult& Hit)
	{
		const UPrimitiveComponent* Part = Hit.GetComponent();
		return Part && Part->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block && !Part->IsSimulatingPhysics();
	}
}

FEnemyRamPath FEnemyRamPath::Look(const AEnemyCharacter& Enemy, const FVector& Direction, const float Distance, const float Width)
{
	// The body over the height it steps on.
	const float Step = 0.5f * Enemy.GetCharacterMovement()->MaxStepHeight;
	const FVector Extent(Enemy.GetSimpleCollisionRadius(), 0.5f * Width, Enemy.GetSimpleCollisionHalfHeight() - Step);
	const FVector From = Enemy.GetActorLocation() + FVector(0.0, 0.0, Step);
	TArray<FHitResult> Hits;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyRam), false, &Enemy);
	Enemy.GetWorld()->SweepMultiByObjectType(Hits, From, From + Direction * Distance, Direction.ToOrientationQuat(),
		FCollisionObjectQueryParams::AllObjects, FCollisionShape::MakeBox(Extent), Params);
	Hits.Sort([](const FHitResult& A, const FHitResult& B) { return A.Time < B.Time; });

	FEnemyRamPath Path;
	for (const FHitResult& Hit : Hits)
	{
		AActor* Actor = Hit.GetActor();
		const ISmashable* Smashable = Cast<ISmashable>(Actor);
		if (!Actor || Path.bWall || Path.Player)
		{
			continue;
		}
		if (APawn* Pawn = Cast<APawn>(Actor))
		{
			Path.Player = Pawn->IsA<AEnemyCharacter>() ? nullptr : Pawn;
		}
		else if (Smashable && Smashable->CanBeSmashed())
		{
			Path.Smashed.AddUnique(Actor);
		}
		else
		{
			// What it touches already is beside it, not ahead.
			Path.bWall = !Hit.bStartPenetrating && EnemyRamPathImpl::IsObstacle(Hit);
		}
	}
	return Path;
}
