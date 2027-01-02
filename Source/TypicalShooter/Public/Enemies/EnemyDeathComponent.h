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
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEnemyRemainsLeft);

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

	/** More heaps its scrap lies in, each as large as the one at FallsTo: from that one, in the body's own axes, cm. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death", meta = (EditCondition = "Composition == EEnemyComposition::Robot"))
	TArray<FVector2D> HeapsAside;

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

	/** Every machine: the remains of a body that itself stays lie where they fell; the other bodies go away with that. Who joins later
	 *  is not told, it asks AreRemainsLeft. */
	UPROPERTY(BlueprintAssignable, Category = "Death")
	FEnemyRemainsLeft OnRemainsLeft;

	UFUNCTION(BlueprintPure, Category = "Death")
	bool AreRemainsLeft() const { return bRemainsLeft; }

	/** How much less than To (in the body's own axes, cm) something of it can go for a wall or an edge, with Room cm around it
	 *  and around the things Beside it. */
	FVector FindShift(const FVector2D& To, double Room, TConstArrayView<FVector2D> Beside = {}) const;

	/** Server: it died; bFalls: it is in the air and can fall. Takes its movement over. Returns how long it is going to fall, s. */
	float Begin(bool bFalls);

	/** Every machine: nobody runs into the dead body; while it falls only the level stops it. */
	void RemoveCollision() const;

	/** Server, once it is down: where what is left of it comes to lie, the heaps of scrap and the tanks. */
	TArray<FVector> FindRemainsPlaces() const;

	/** Server: the body goes away. */
	void LeaveRemains() const;

	/** Server: the body stays, its remains come after Time, s. */
	void LeaveRemainsIn(float Time);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleLanded(const FHitResult& Floor);

	float EstimateFallTime() const;
	void LieDown();
	/** To, in the body's own axes, in the world. */
	FVector TurnToWorld(const FVector2D& To) const;
	TArray<FVector> FindHeapPlaces() const;
	void LeaveBesideBody();

	UFUNCTION()
	void OnRep_Fell();

	UFUNCTION()
	void OnRep_Down();

	UFUNCTION()
	void OnRep_RemainsLeft();

	/** It was killed in the air. Before bDown: a machine told both at once hears them in that order. */
	UPROPERTY(ReplicatedUsing = OnRep_Fell)
	bool bFell = false;

	UPROPERTY(ReplicatedUsing = OnRep_Down)
	bool bDown = false;

	UPROPERTY(ReplicatedUsing = OnRep_RemainsLeft)
	bool bRemainsLeft = false;

	UPROPERTY(Replicated)
	FVector_NetQuantize10 FallShift = FVector::ZeroVector;
};
