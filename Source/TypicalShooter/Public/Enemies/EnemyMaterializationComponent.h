// An enemy in the materialization circle (Materialization R9-R12, R17): until the circle is at its top it stands still, takes no damage
// and lets every machine show the shots that did nothing; the dead do not vanish.

#pragma once

#include "ActiveGameplayEffectHandle.h"
#include "Engine/NetSerialization.h"
#include "Materialization/MaterializationComponent.h"
#include "EnemyMaterializationComponent.generated.h"

struct FShotDamage;
struct FHitResult;

/** Direction: where the shot flew. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMaterializationHitBlocked, FVector, Location, FVector, Direction);

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API UEnemyMaterializationComponent : public UMaterializationComponent
{
	GENERATED_BODY()

public:
	/** Every machine: a shot hit the enemy in its circle and did nothing. */
	UPROPERTY(BlueprintAssignable, Category = "Materialization")
	FMaterializationHitBlocked OnHitBlocked;

protected:
	virtual void BeginPlay() override;
	virtual bool CanVanish() const override;
	virtual void HandleStarted(EMaterializationPass Pass) override;
	virtual void HandleDone(EMaterializationPass Pass) override;

private:
	void HandleHitBlocked(const FShotDamage& Damage, const FHitResult& Hit);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastHitBlocked(FVector_NetQuantize Location, FVector_NetQuantizeNormal Direction);

	FActiveGameplayEffectHandle Invulnerable;
};
