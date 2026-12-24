// Puzzle triggers counted by shots (ArenaPuzzles R2): a target (any hit) and a destructible object (durability).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaDestructibleVariant.h"
#include "ArenaShotTrigger.generated.h"

class USimpleDamageReceiverComponent;
class UStaticMeshComponent;

/** Used when its durability is used up; if that did not count it shrugs the damage off (restored at once). */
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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle")
	TObjectPtr<USimpleDamageReceiverComponent> DamageReceiver;

private:
	void OnDepleted();
};

/** A target: any damaging hit counts it (the tiny durability of its blueprint). */
UCLASS()
class TYPICALSHOOTER_API AArenaTargetTrigger : public AArenaShotTrigger
{
	GENERATED_BODY()

public:
	AArenaTargetTrigger();
};

/** A destructible object: counted when destroyed (DamageReceiver->MaxDurability); its look is one of the variants
 * (PuzzleSlots R11), replicated. */
UCLASS()
class TYPICALSHOOTER_API AArenaDestructibleTrigger : public AArenaShotTrigger
{
	GENERATED_BODY()

public:
	AArenaDestructibleTrigger();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server, before FinishSpawning: mesh, size and durability of the variant. */
	void SetVariant(const FArenaDestructibleVariant& InVariant);

	UFUNCTION(BlueprintPure, Category = "Puzzle")
	const FArenaDestructibleVariant& GetVariant() const { return Variant; }

	/** Every machine: Mesh takes the variant's mesh and size, standing on the trigger's floor; without a variant it stays as in the blueprint. */
	UFUNCTION(BlueprintCallable, Category = "Puzzle")
	void ShowVariant(UStaticMeshComponent* Mesh) const;

private:
	UPROPERTY(Replicated)
	FArenaDestructibleVariant Variant;
};
