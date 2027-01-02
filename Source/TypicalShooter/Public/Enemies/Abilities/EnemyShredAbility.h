// The scavenger grinds a pile of scrap into its tank (ServiceRobots R15): stands over it for a moment, then takes as much as fits.
// It has no graph: the blueprint made of it only holds the numbers.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyShredAbility.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyShredAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	UEnemyShredAbility();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Shred", meta = (ClampMin = "0", Units = "s"))
	float ShredTime = 0.f;

	/** A pile within Range, horizontally, and room for it. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;
	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override;
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	float Elapsed = 0.f;
};
