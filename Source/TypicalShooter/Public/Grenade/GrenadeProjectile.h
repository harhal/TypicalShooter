// A grenade (ItemUpgrades R4, receiver abilities R13-R15): a shot that bounces and rolls off what it touches, deals no damage by
// touching, and explodes when its fuse ends (server).

#pragma once

#include "CoreMinimal.h"
#include "Shooting/ShotProjectile.h"
#include "GrenadeProjectile.generated.h"

struct FGrenadeSnapshot;

UCLASS()
class TYPICALSHOOTER_API AGrenadeProjectile : public AShotProjectile
{
	GENERATED_BODY()

public:
	AGrenadeProjectile();

	/** A grenade of the old receivers: flies with Velocity, the fuse starts now. Owner / instigator: the thrower. */
	static AGrenadeProjectile* Throw(UWorld* World, const FVector& Location, const FVector& Velocity,
		const FGrenadeSnapshot& Snapshot, AActor* Thrower, TSubclassOf<AGrenadeProjectile> Class);

	bool IsStuck() const { return bStuck; }

	/** Explodes here and removes the grenade (server). */
	void Explode();

	/** Bounces off whatever it hits. */
	virtual bool HandleShotHit(const FHitResult& Hit) override { return false; }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;
	virtual void ApplyParams() override;
	/** Lies where it stopped until the fuse ends. */
	virtual void OnStopped(const FHitResult& Hit) override {}

private:
	/** Sticky curse: the first contact attaches the grenade (server). */
	UFUNCTION()
	void OnBounce(const FHitResult& Hit, const FVector& ImpactVelocity);

	bool bStuck = false;

	FTimerHandle FuseTimer;
};
