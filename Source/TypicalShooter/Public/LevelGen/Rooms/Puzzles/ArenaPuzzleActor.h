// The live arena puzzle (ArenaPuzzles R5-R8): waits for its arena to be cleared, counts its triggers (a
// timed one from the first counted trigger, reset on timeout), then plays its follow-up fight in the arena and is
// solved: from then on it powers its targets (TileStates R8). Server logic; its progress replicates
// and what it powers shows it with its power lamps (TileStates R38e): the puzzle draws nothing and only counts.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleLamps.h"
#include "ArenaPuzzleActor.generated.h"

class AArenaPuzzleTrigger;
class ALevelArena;
class ALevelMechanism;
class ULevelStateComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnArenaPuzzleProgress, class AArenaPuzzle*);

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

	EArenaPuzzleState GetState() const { return Progress.State; }
	bool IsSolved() const { return Progress.State == EArenaPuzzleState::Solved; }
	int32 GetTriggerCount() const;
	int32 GetCountedCount() const { return Progress.Counted; }
	/** Seconds left of a running timer, 0 if none runs. */
	float GetTimeLeft() const;
	const FArenaPuzzleProgress& GetProgress() const { return Progress; }

	/** Adds a lamp per trigger and for the follow-up: their states and blink intervals now (ArenaPuzzles R8). */
	void AddLamps(TArray<EArenaLampState>& LampStates, TArray<float>& Intervals) const;
	/** On every machine when the lamps have to change; every frame while a timer runs (the blink speeds up). */
	FOnArenaPuzzleProgress& GetProgressChangedDelegate() { return ProgressChanged; }

	/** Its triggers and mechanisms are its sources; solved, it powers its targets for good (TileStates R8, R9f). */
	ULevelStateComponent* GetStates() const { return States; }

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

private:
	void OnArenaFightOver(ALevelArena* Over);
	/** Links the triggers and mechanisms as sources; the triggers await the cleared arena and are sealed by its fights (TileStates R9g, R3). */
	void LinkSources();
	void Activate();
	/** The sources that power now; all of them: the follow-up or solved. */
	void Recount();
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
	/** Tells who shows the progress; ticks while a timer runs. */
	void NotifyProgress();

	UPROPERTY(ReplicatedUsing = OnRep_Progress)
	FArenaPuzzleProgress Progress;

	UPROPERTY(VisibleAnywhere, Category = "State")
	TObjectPtr<ULevelStateComponent> States;

	bool bFollowUpStarted = false;
	FOnArenaPuzzleProgress ProgressChanged;
};
