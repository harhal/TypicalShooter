// The status "plasmed" (IchorAndBomb R18-R20): whoever NeoPlasma covers has State.Plasmed and burns until it wears off. Covered again,
// it only lasts longer. Its duration, period and damage are in the blueprint made of it.

#pragma once

#include "GameplayEffect.h"
#include "Shooting/ShotDamage.h"
#include "PlasmedEffect.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UPlasmedEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UPlasmedEffect();

	/** The same at every level (R18). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Plasmed")
	FShotDamage DamagePerSecond;

	/** Of one period. */
	FShotDamage GetPeriodDamage() const;
	float GetPeriod() const { return Period.GetValueAtLevel(1.f); }
	/** Seconds it holds after the last time it was given. */
	float GetDuration() const;

	/** Server: gives Status to Actor or prolongs it; Source is credited with its damage. Does nothing to who has no ability system. */
	static void Give(AActor& Actor, TSubclassOf<UPlasmedEffect> Status, AActor* Source);

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
