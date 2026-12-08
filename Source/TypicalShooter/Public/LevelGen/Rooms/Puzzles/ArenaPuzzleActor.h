// The live arena puzzle (ArenaPuzzles R5-R8): waits for its arena to be cleared, arms its triggers, counts them (a
// timed one from the first counted trigger, reset on timeout), then plays its follow-up fight in the arena and is
// solved. Server logic; its progress replicates and drives a row of lamps along the actor's Y axis on every machine.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleLamps.h"
#include "ArenaPuzzleActor.generated.h"

class AArenaPuzzle;
class AArenaPuzzleTrigger;
class ALevelArena;
class ALevelMechanism;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnArenaPuzzleSolved, AArenaPuzzle*);

UCLASS()
class TYPICALSHOOTER_API AArenaPuzzle : public AActor
{
	GENERATED_BODY()

public:
	AArenaPuzzle();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	// Set by the builder before FinishSpawning (server).
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	FArenaPuzzleSpec Spec;

	UPROPERTY(EditAnywhere, Category = "Puzzle")
	TObjectPtr<ALevelArena> Arena;

	/** Its triggers, but for PowerMechanisms. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	TArray<TObjectPtr<AArenaPuzzleTrigger>> Triggers;

	/** The triggers of a PowerMechanisms puzzle: counted while active. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	TArray<TObjectPtr<ALevelMechanism>> Mechanisms;

	/** The follow-up fight (its wave / boss); empty = solved when all triggers are counted. */
	UPROPERTY(EditAnywhere, Category = "Puzzle")
	TArray<FEnemyWave> FollowUpWaves;

	UPROPERTY(EditAnywhere, Category = "Lamps")
	TObjectPtr<UStaticMesh> LampMesh;

	UPROPERTY(EditAnywhere, Category = "Lamps")
	TSoftObjectPtr<UMaterialInterface> LitMaterial;

	UPROPERTY(EditAnywhere, Category = "Lamps")
	TSoftObjectPtr<UMaterialInterface> UnlitMaterial;

	/** Distance between lamp centres. */
	UPROPERTY(EditAnywhere, Category = "Lamps", meta = (ClampMin = 0))
	float LampSpacing = 40.f;

	/** Lamp size (cube scale). */
	UPROPERTY(EditAnywhere, Category = "Lamps")
	FVector LampScale = FVector(0.2f);

	EArenaPuzzleState GetState() const { return Progress.State; }
	bool IsSolved() const { return Progress.State == EArenaPuzzleState::Solved; }
	int32 GetTriggerCount() const;
	int32 GetCountedCount() const { return Progress.Counted; }
	/** Seconds left of a running timer, 0 if none runs. */
	float GetTimeLeft() const;
	const FArenaPuzzleProgress& GetProgress() const { return Progress; }
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetLamps() const { return Lamps; }

	FOnArenaPuzzleSolved& GetSolvedDelegate() { return Solved; }

protected:
	virtual void BeginPlay() override;

private:
	void OnArenaFightOver(ALevelArena* Over);
	void OnTriggerCounted(AArenaPuzzleTrigger* Trigger);
	void Activate();
	void CountMechanisms();
	void OnAllCounted();
	void StartFollowUp();
	void TimeOut();
	void Solve();
	void SetState(EArenaPuzzleState State);
	void SetCounted(int32 Counted);
	void SetTimer(float End);

	/** Server world time, the same on clients (game state). */
	float GetSyncedTime() const;
	UFUNCTION()
	void OnRep_Progress();
	/** Lamp count follows the progress; materials by state and blink; ticks while a lamp blinks or a timer runs. */
	void UpdateLamps();

	UPROPERTY(ReplicatedUsing = OnRep_Progress)
	FArenaPuzzleProgress Progress;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Lamps;

	bool bFollowUpStarted = false;
	FOnArenaPuzzleSolved Solved;
};
