#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"

#include "GameFramework/Actor.h"

UEnemyWeakSpotComponent::UEnemyWeakSpotComponent()
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	CanCharacterStepUpOn = ECB_No;
	InitSphereRadius(15.f);
}

float UEnemyWeakSpotComponent::GetMultiplier() const
{
	return DamageMultiplier > 0.f ? DamageMultiplier : EnemyWeakSpots::DefaultMultiplier(Kind);
}

const UEnemyWeakSpotComponent* UEnemyWeakSpotComponent::FindHit(const AActor& Actor, const FVector& Start,
	const FVector& Direction, const float ShotRadius)
{
	const TInlineComponentArray<UEnemyWeakSpotComponent*> Spots(&Actor);
	if (Spots.IsEmpty())
	{
		return nullptr;
	}
	// The straight path through the whole actor: from Start past the far side of its bounds.
	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);
	const FVector Dir = Direction.GetSafeNormal();
	const FVector End = Start + Dir * (FVector::Dist(Start, Origin) + Extent.Size() * 2.0);

	TArray<FEnemyHitPart, TInlineAllocator<4>> Parts = { FEnemyHitPart() }; // the body
	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		const UEnemyWeakSpotComponent* Spot = Spots[Index];
		const FVector Center = Spot->GetComponentLocation();
		const double Reach = Spot->GetScaledSphereRadius() + ShotRadius;
		if (FVector::DistSquared(FMath::ClosestPointOnSegment(Center, Start, End), Center) <= Reach * Reach)
		{
			Parts.Add({ Index, Spot->GetMultiplier() });
		}
	}
	const TOptional<FEnemyHitPart> Hit = EnemyWeakSpots::PickHit(Parts);
	return Hit.IsSet() && Hit->Zone != INDEX_NONE ? Spots[Hit->Zone] : nullptr;
}
