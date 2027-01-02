// An enemy that lunges and bites (enemy tactics R14): low and fast, it closes in (Pressure / Flank) and runs where it goes, no
// strafing. The lunge is an ability (UEnemyLungeAbility) its behaviour tree uses; this class carries the attack's phase, which
// every client animates. The scavenger is built on it (EnemyScavenger.h).

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "Enemies/Types/EnemyMeleeState.h"
#include "EnemyLunger.generated.h"

class UEnemyTelegraphComponent;

UCLASS()
class TYPICALSHOOTER_API AEnemyLunger : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyLunger();

	UFUNCTION(BlueprintPure, Category = "Enemy|Lunger")
	EEnemyMeleeState GetMeleeState() const { return MeleeState; }

	/** How long the phase lasts, at most: its clip is played that long. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Lunger")
	float GetMeleeStateDuration() const { return MeleeStateDuration; }

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }

	/** Summoned by the summoner it rises this long before it moves or attacks (the arrival clip's length); 0: ready at once. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Lunger", meta = (ClampMin = "0", Units = "s"))
	float ArriveTime = 0.f;

	virtual void ArriveSummoned() override;
	virtual bool IsAttackLocked() const override;

	/** Server: the phase of the attack and how long it lasts at most. */
	void SetMeleeState(EEnemyMeleeState State, float Duration);

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	/** Server: when it has arrived. */
	double ArrivedAt = 0.0;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Lunger")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	/** Replicated: clients animate the attack's phases. */
	UPROPERTY(Replicated)
	EEnemyMeleeState MeleeState = EEnemyMeleeState::Idle;

	/** Replicated: the phase's clip is played this fast. */
	UPROPERTY(Replicated)
	float MeleeStateDuration = 0.f;
};
