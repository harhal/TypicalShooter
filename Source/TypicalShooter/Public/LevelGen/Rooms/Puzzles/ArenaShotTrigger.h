// Puzzle triggers counted by shots (ArenaPuzzles R2): a target (any hit) and a destructible object (durability).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "ArenaShotTrigger.generated.h"

class USimpleDamageReceiverComponent;

/** Counted when its durability is used up while armed; an unarmed one shrugs the damage off (restored at once). */
UCLASS(Abstract)
class TYPICALSHOOTER_API AArenaShotTrigger : public AArenaPuzzleTrigger
{
	GENERATED_BODY()

public:
	AArenaShotTrigger();

	USimpleDamageReceiverComponent* GetDamageReceiver() const { return DamageReceiver; }

protected:
	virtual void BeginPlay() override;
	virtual void OnReset() override;
	virtual void UpdateLook() override;

	/** Counted: the body is hidden and stops blocking (a destroyed object). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle")
	bool bHideWhenCounted = false;

	UPROPERTY(VisibleAnywhere, Category = "Puzzle")
	TObjectPtr<USimpleDamageReceiverComponent> DamageReceiver;

private:
	void OnDepleted();
};

/** A target: any damaging hit counts it. */
UCLASS()
class TYPICALSHOOTER_API AArenaTargetTrigger : public AArenaShotTrigger
{
	GENERATED_BODY()

public:
	AArenaTargetTrigger();
};

/** A destructible object: counted when destroyed (DamageReceiver->MaxDurability). */
UCLASS()
class TYPICALSHOOTER_API AArenaDestructibleTrigger : public AArenaShotTrigger
{
	GENERATED_BODY()

public:
	AArenaDestructibleTrigger();
};
