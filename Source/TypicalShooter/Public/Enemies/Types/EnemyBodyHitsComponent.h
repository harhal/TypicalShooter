// Tells an enemy's animation blueprint on every machine which hits the body takes, so it can rock the pose
// (Docs/Features/EnemyHitReactions.md). Every enemy has one; a body with states of its own derives from it.

#pragma once

#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "EnemyBodyHitsComponent.generated.h"

class UAnimInstance;
struct FHitResult;
struct FShotDamage;

/** Direction: where the shot flew, in the enemy's own space (X is its front). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEnemyBodyHit, FVector, Direction, float, Damage);

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API UEnemyBodyHitsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnemyBodyHitsComponent();

	/** Every machine; damage without a direction (a floor zone) tells nothing. */
	UPROPERTY(BlueprintAssignable, Category = "Body")
	FEnemyBodyHit OnHit;

	/** Animation blueprint that shows the hits over the finished pose of the enemy's mesh; empty when its own one does. Set here
	 *  and not on the mesh, which the player may share. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Body")
	TSubclassOf<UAnimInstance> HitLayer;

protected:
	virtual void BeginPlay() override;

private:
	void HandleDamage(const FShotDamage& Damage, const FHitResult& Hit);

	/** Direction in the world. A lost one only costs a swing. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastHit(FVector_NetQuantizeNormal Direction, float Damage);
};
