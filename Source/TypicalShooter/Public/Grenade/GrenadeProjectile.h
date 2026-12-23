// Thrown grenade (receiver abilities R13-R15): bounces and rolls (projectile movement with bounce and friction), keeps
// the snapshot it was thrown with and explodes with its explosion behavior when the fuse ends (server).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Grenade/GrenadeTypes.h"
#include "GrenadeProjectile.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class TYPICALSHOOTER_API AGrenadeProjectile : public AActor
{
	GENERATED_BODY()

public:
	AGrenadeProjectile();

	/** Spawns a grenade of Class at Location flying with Velocity; the fuse starts now. Owner / instigator: the thrower. */
	static AGrenadeProjectile* Throw(UWorld* World, const FVector& Location, const FVector& Velocity,
		const FGrenadeSnapshot& Snapshot, AActor* Thrower, TSubclassOf<AGrenadeProjectile> Class);

	const FGrenadeSnapshot& GetSnapshot() const { return Snapshot; }
	bool IsStuck() const { return bStuck; }

	/** Runs the explosion behavior here and removes the grenade (server). */
	void Explode();

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UProjectileMovementComponent> Movement;

private:
	/** Sticky curse: the first contact attaches the grenade (server). */
	UFUNCTION()
	void OnBounce(const FHitResult& Hit, const FVector& ImpactVelocity);
	void StickTo(USceneComponent& Parent);

	UPROPERTY()
	FGrenadeSnapshot Snapshot;

	bool bStuck = false;

	FTimerHandle FuseTimer;
};
