// The pool of plasma a NeoPlasma blast leaves (NeoPlasma R4a): a hazard zone that burns from the start, hurts enemies as well as
// players, spares whoever it came out of and does not set off the cores lying in it.

#pragma once

#include "Enemies/Types/EnemyHazardZone.h"
#include "NeoPlasma/NeoPlasmaPool.h"
#include "EnemyPlasmaPool.generated.h"

UCLASS()
class TYPICALSHOOTER_API AEnemyPlasmaPool : public AEnemyHazardZone, public INeoPlasmaPool
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Plasma Pool", meta = (ClampMin = "0", Units = "cm"))
	float PoolRadius = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Plasma Pool", meta = (ClampMin = "0", Units = "s"))
	float PoolTime = 0.f;

	/** Physical, at level 1. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Plasma Pool", meta = (ClampMin = "0"))
	float DamagePerSecond = 0.f;

	virtual void Spill(float DamageScale, AActor* Source, const AActor* InSpared) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual bool CanBurn(const AActor& Actor) const override;

private:
	TWeakObjectPtr<const AActor> Spared;
};
