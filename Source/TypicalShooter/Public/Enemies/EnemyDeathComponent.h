// How an enemy dies (DeathEffects): killed in the air it falls to the floor first, then every machine is told that it is down, and
// its blueprint shows the rest (a demon burns, a robot falls apart). When the body goes away, a robot leaves its pile of scrap.

#pragma once

#include "Components/ActorComponent.h"
#include "Enemies/EnemyComposition.h"
#include "EnemyDeathComponent.generated.h"

class AScrapPile;
struct FHitResult;

/** bInstant: it was down before this machine saw it, skip how it fell. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEnemyBodyDown, bool, bInstant);

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API UEnemyDeathComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnemyDeathComponent();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death")
	EEnemyComposition Composition = EEnemyComposition::None;

	/** What a robot leaves; its blueprint may change it by how it died (the head is gone). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Death", meta = (EditCondition = "Composition == EEnemyComposition::Robot"))
	TSubclassOf<AScrapPile> Pile;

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

	UFUNCTION()
	void OnRep_Down();

	UPROPERTY(ReplicatedUsing = OnRep_Down)
	bool bDown = false;
};
