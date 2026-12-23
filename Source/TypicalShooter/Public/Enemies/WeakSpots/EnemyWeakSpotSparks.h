// A short burst of pixel sparks at a weak spot hit (enemy tactics R26): a few small emissive cubes flying out and
// shrinking, spawned locally on every machine (not replicated), gone after their
// lifetime. Numbers: UEnemyWeakSpotSettings::Sparks.

#pragma once

#include "GameFramework/Actor.h"
#include "EnemyWeakSpotSparks.generated.h"

class UStaticMeshComponent;

UCLASS(NotPlaceable)
class TYPICALSHOOTER_API AEnemyWeakSpotSparks : public AActor
{
	GENERATED_BODY()

public:
	AEnemyWeakSpotSparks();

	/** Spawns a burst at Location in Color. */
	static AEnemyWeakSpotSparks* Spawn(UWorld& World, const FVector& Location, const FLinearColor& Color);

	virtual void Tick(float DeltaSeconds) override;

private:
	void Build(const FLinearColor& Color);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Pieces;

	TArray<FVector> Velocities;
	float Age = 0.f;
};
