// The pool of plasma a NeoPlasma blast leaves (NeoPlasma R4a): a hazard zone that burns from the start and covers enemies as well as
// players with plasma (IchorAndBomb R18, R19: only that status hurts), spares whoever it came out of and does not set off the cores lying in it.

#pragma once

#include "Enemies/Types/EnemyHazardZone.h"
#include "NeoPlasma/NeoPlasmaPool.h"
#include "EnemyPlasmaPool.generated.h"

class UPlasmedEffect;

UCLASS()
class TYPICALSHOOTER_API AEnemyPlasmaPool : public AEnemyHazardZone, public INeoPlasmaPool
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Plasma Pool", meta = (ClampMin = "0", Units = "cm"))
	float PoolRadius = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Plasma Pool", meta = (ClampMin = "0", Units = "s"))
	float PoolTime = 0.f;

	/** What who stands in it gets, every Damage Interval anew. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Plasma Pool")
	TSubclassOf<UPlasmedEffect> Status;

	virtual void Spill(AActor* Source, const AActor* InSpared) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual bool CanBurn(const AActor& Actor) const override;
	virtual void BurnActor(AActor& Actor) const override;

private:
	TWeakObjectPtr<const AActor> Spared;
};
