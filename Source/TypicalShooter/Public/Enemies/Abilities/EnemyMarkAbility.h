// The caster's mark (enemy tactics R19, enemy behaviour trees R4): a hazard zone on the floor under the target that only shows
// the spot for MarkDelay, then burns by itself for ZoneTime. The mark stays where it was put. Broken before it burns, it is
// taken away. The order of the steps is the blueprint's graph.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyMarkAbility.generated.h"

class AEnemyHazardZone;

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyMarkAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	/** The mark only shows the spot this long: the time to step out. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Mark", meta = (ClampMin = "0", Units = "s"))
	float MarkDelay = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Mark", meta = (ClampMin = "0", Units = "cm"))
	float ZoneRadius = 0.f;

	/** It burns this long. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Mark", meta = (ClampMin = "0", Units = "s"))
	float ZoneTime = 0.f;

	/** Physical damage per second in the fire at level 1 (the enemy level scales it like shots). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Mark", meta = (ClampMin = "0"))
	float ZoneDamagePerSecond = 0.f;

	/** The floor under the target is looked for this far down; without one the mark is at the target's feet. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Mark", meta = (ClampMin = "0", Units = "cm"))
	float FloorProbe = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Mark")
	TSubclassOf<AEnemyHazardZone> ZoneClass;

	/** Mark the floor under the target; where the mark is. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Mark")
	FVector PlaceMark();

	/** The zone of the latest use while it exists. */
	AEnemyHazardZone* GetZone() const { return Zone.Get(); }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	FVector FindFloorUnder(const AActor& Marked) const;

	TWeakObjectPtr<AEnemyHazardZone> Zone;
};
