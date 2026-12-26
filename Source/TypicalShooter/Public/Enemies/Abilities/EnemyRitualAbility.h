// The summoner's ritual (enemy tactics R18, enemy behaviour trees R4): a circle on the floor for RitualTime, then SummonCount
// minions around the enemy at its level, never more than MaxMinions of its own alive. Broken, it summons nobody. The order
// of the steps is the blueprint's graph.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyRitualAbility.generated.h"

class AEnemyHazardZone;

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyRitualAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ritual")
	TSubclassOf<AEnemyCharacter> MinionClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ritual", meta = (ClampMin = "1"))
	int32 SummonCount = 0;

	/** Its own minions alive at once, at most. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ritual", meta = (ClampMin = "1"))
	int32 MaxMinions = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ritual", meta = (ClampMin = "0.1", Units = "s"))
	float RitualTime = 0.f;

	/** Minions appear within this distance of the enemy; the circle has this radius. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ritual", meta = (ClampMin = "0", Units = "cm"))
	float SummonRadius = 0.f;

	/** They appear on a ring at this share of SummonRadius, spread evenly. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ritual", meta = (ClampMin = "0", ClampMax = "1"))
	float RingShare = 0.f;

	/** The circle on the floor: a zone that only marks. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Ritual")
	TSubclassOf<AEnemyHazardZone> CircleClass;

	/** Show the circle under the enemy until the ability ends. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Ritual")
	void ShowCircle();

	/** Minions around the enemy, as many as there is room for; how many came. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Ritual")
	int32 Summon();

	/** The floor under the enemy. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Ritual")
	FVector GetFloor() const;

	UFUNCTION(BlueprintPure, Category = "Enemy|Ritual")
	int32 GetAliveMinions() const;

	AEnemyHazardZone* GetCircle() const { return Circle.Get(); }

	/** Only with room for another minion. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* Target) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	AEnemyCharacter* SummonOne(AEnemyCharacter& Enemy, int32 Index, int32 Count) const;

	TArray<TWeakObjectPtr<AEnemyCharacter>> Minions;
	TWeakObjectPtr<AEnemyHazardZone> Circle;
};
