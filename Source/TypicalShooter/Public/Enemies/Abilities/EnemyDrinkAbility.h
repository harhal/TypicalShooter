// The leech drinks a puddle (BloodAndLeech R5): stands at it for DrinkTime, then the blood is in its tank, as much as fits. It has
// no graph: the blueprint made of it only holds the numbers.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyDrinkAbility.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyDrinkAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	UEnemyDrinkAbility();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Drink", meta = (ClampMin = "0", Units = "s"))
	float DrinkTime = 0.f;

	/** Only blood, and only with room in the tank. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;
	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override { Elapsed = 0.f; }

private:
	float Elapsed = 0.f;
};
