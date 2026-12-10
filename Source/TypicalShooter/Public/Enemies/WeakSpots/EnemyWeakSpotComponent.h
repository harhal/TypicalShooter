// A weak spot of an enemy (enemy tactics R23): a sphere on a bone, socket or the capsule with a kind and a damage
// multiplier. It has no collision of its own: a projectile that hits the enemy checks which zones its straight path
// crosses (FindHit), so the capsule hit and the zone are one hit (R24).

#pragma once

#include "Components/SphereComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpots.h"
#include "EnemyWeakSpotComponent.generated.h"

UCLASS(ClassGroup = (Enemies), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UEnemyWeakSpotComponent : public USphereComponent
{
	GENERATED_BODY()

public:
	UEnemyWeakSpotComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weak Spot")
	EEnemyWeakSpotKind Kind = EEnemyWeakSpotKind::Head;

	/** Damage multiplier; 0 = the kind's default (head x2, core x1.5). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weak Spot", meta = (ClampMin = "0"))
	float DamageMultiplier = 0.f;

	UFUNCTION(BlueprintPure, Category = "Weak Spot")
	float GetMultiplier() const;

	/** The zone of Actor that a shot flying from Start along Direction (radius ShotRadius) crosses with the highest
	 *  multiplier, or null for the body. */
	static const UEnemyWeakSpotComponent* FindHit(const AActor& Actor, const FVector& Start, const FVector& Direction, float ShotRadius);
};
