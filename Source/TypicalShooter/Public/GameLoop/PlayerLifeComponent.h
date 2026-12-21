// A player's life in a run (GameLoop R12): while mortal, health reaching zero kills the player instead of refilling.
// Death is final for the run: the body ragdolls, movement and abilities stop, the owning player's pawn input is off.
// Replicated, so every machine knows who is dead (spectating, the run's outcome).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerLifeComponent.generated.h"

class UHealthComponent;
class UPlayerLifeComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FPlayerDiedDelegate, UPlayerLifeComponent&);

UCLASS(ClassGroup = (GameLoop), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UPlayerLifeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlayerLifeComponent();

	/** Server: mortal = depleted health kills (a run); not mortal = the health component refills (lobby, test maps). */
	void SetMortal(bool bInMortal);
	bool IsMortal() const { return bMortal; }

	/** Server: dies now (depleted health while mortal, surrender). Once. */
	void Die();

	UFUNCTION(BlueprintPure, Category = "GameLoop")
	bool IsDead() const { return bDead; }

	/** Fires on every machine when the owner dies (server: in Die, clients: on replication). */
	FPlayerDiedDelegate& GetDiedDelegate() { return DiedDelegate; }

	static UPlayerLifeComponent* Find(const AActor* Actor);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	void OnHealthDepleted();
	void ApplyMortality() const;
	/** Stops the body on this machine: movement, abilities, the local player's pawn input. */
	void ApplyDeath();

	UFUNCTION()
	void OnRep_Dead();

	UHealthComponent* FindHealth() const;

	UPROPERTY(ReplicatedUsing = OnRep_Dead)
	bool bDead = false;

	/** Replicated: the owning client knows it is in a run (surrender, GameLoop R16). */
	UPROPERTY(Replicated)
	bool bMortal = false;
	/** The health component's own refill setting, used while not mortal. */
	bool bRefillWhenImmortal = true;
	bool bDeathApplied = false;
	FPlayerDiedDelegate DiedDelegate;
};
