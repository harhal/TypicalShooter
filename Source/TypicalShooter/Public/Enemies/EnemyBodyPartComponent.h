// A part of an enemy's body with a collider of its own (BossCentaur R5, R13): shots hit the part, not the movement capsule. A weak
// spot attached to a part is hit exactly when the part is. A shield part stops shots. For bodies without a skinned mesh and for
// what is not a bone of it (a bucket in the hands, a tank on the back).

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Shooting/ShotBlocker.h"
#include "EnemyBodyPartComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEnemyShotBlockedDynamic, FVector, Location);

UCLASS(ClassGroup = (Enemies), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UEnemyBodyPartComponent : public UBoxComponent, public IShotBlocker
{
	GENERATED_BODY()

public:
	UEnemyBodyPartComponent();

	/** Shots that hit it do no damage and fly no further. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body Part")
	bool bShield = false;

	/** Every machine: the shield stopped a shot (sparks, a clang). */
	UPROPERTY(BlueprintAssignable, Category = "Body Part")
	FEnemyShotBlockedDynamic OnShotBlocked;

	/** Every machine: the enemy it belongs to is dead. The part stops no more shots. */
	virtual void HandleOwnerDied();

	virtual bool BlocksShots() const override { return bShield; }
	virtual void NotifyShotBlocked(const FVector& Location) override;

private:
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastShotBlocked(FVector_NetQuantize Location);
};
