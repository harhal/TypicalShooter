// How an enemy dies (DeathEffects): killed in the air it falls to the floor first, then every machine is told that it is down, and
// its blueprint shows the rest (a demon burns, a robot falls apart). When the body goes away, a robot leaves its scrap.

#pragma once

#include "Components/ActorComponent.h"
#include "Enemies/EnemyComposition.h"
#include "EnemyDeathComponent.generated.h"

struct FHitResult;

/** bInstant: it was down before this machine saw it, skip how it fell. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEnemyBodyDown, bool, bInstant);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEnemyBodyFall);

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API UEnemyDeathComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnemyDeathComponent();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death")
	EEnemyComposition Composition = EEnemyComposition::None;

	/** How much scrap a robot leaves, 1 is a full pile. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death", meta = (ClampMin = "0", EditCondition = "Composition == EEnemyComposition::Robot"))
	float Scrap = 0.f;

	/** Where the remains of the body lie once its fall is over, from where it stood, in its own axes, cm. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death", meta = (EditCondition = "Composition == EEnemyComposition::Robot"))
	FVector2D FallsTo = FVector2D::ZeroVector;

	/** Every machine, from OnDown on: a wall or an edge is where it would fall, so its body has to go this much aside while it falls, cm. */
	UFUNCTION(BlueprintPure, Category = "Death")
	FVector GetFallShift() const { return FallShift; }

	/** Every machine: killed in the air it goes down, OnDown follows when it meets the floor. */
	UPROPERTY(BlueprintAssignable, Category = "Death")
	FEnemyBodyFall OnFall;

	/** It is dead and has not met the floor yet. */
	UFUNCTION(BlueprintPure, Category = "Death")
	bool IsFalling() const { return bFell && !bDown; }

	/** Every machine: the dead body lies on the floor. */
	UPROPERTY(BlueprintAssignable, Category = "Death")
	FEnemyBodyDown OnDown;

	UFUNCTION(BlueprintPure, Category = "Death")
	bool IsDown() const { return bDown; }

	/** Server: it died; bFalls: it is in the air and can fall. Takes its movement over. Returns how long it is going to fall, s. */
	float Begin(bool bFalls);

	/** Every machine: nobody runs into the dead body; while it falls only the level stops it. */
	void RemoveCollision() const;

	/** Server: the body goes away. */
	void LeaveRemains() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleLanded(const FHitResult& Floor);

	float EstimateFallTime() const;
	void LieDown();
	/** FallsTo in the world. */
	FVector GetFall() const;
	FVector FindFallShift() const;

	UFUNCTION()
	void OnRep_Fell();

	UFUNCTION()
	void OnRep_Down();

	/** It was killed in the air. Before bDown: a machine told both at once hears them in that order. */
	UPROPERTY(ReplicatedUsing = OnRep_Fell)
	bool bFell = false;

	UPROPERTY(ReplicatedUsing = OnRep_Down)
	bool bDown = false;

	UPROPERTY(Replicated)
	FVector_NetQuantize10 FallShift = FVector::ZeroVector;
};
