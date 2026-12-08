// The live arena puzzle (ArenaPuzzles R5-R7): waits for its arena to be cleared, arms its triggers, counts them (a
// timed one from the first counted trigger, reset on timeout), then plays its follow-up fight in the arena and is
// solved. Server logic.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "ArenaPuzzleActor.generated.h"

class AArenaPuzzle;
class AArenaPuzzleTrigger;
class ALevelArena;
class ALevelMechanism;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnArenaPuzzleSolved, AArenaPuzzle*);

UENUM(BlueprintType)
enum class EArenaPuzzleState : uint8
{
	/** Its arena is not cleared yet. */
	Waiting,
	/** Counting triggers. */
	Active,
	/** All triggers counted, the follow-up fight goes on. */
	FollowUp,
	Solved,
};

UCLASS()
class TYPICALSHOOTER_API AArenaPuzzle : public AActor
{
	GENERATED_BODY()

public:
	AArenaPuzzle();

	virtual void Tick(float DeltaSeconds) override;

	// Set by the builder before FinishSpawning.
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

	EArenaPuzzleState GetState() const { return State; }
	bool IsSolved() const { return State == EArenaPuzzleState::Solved; }
	int32 GetTriggerCount() const;
	int32 GetCountedCount() const { return CountedCount; }
	/** Seconds left of a running timer, 0 if none runs. */
	float GetTimeLeft() const;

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

	EArenaPuzzleState State = EArenaPuzzleState::Waiting;
	int32 CountedCount = 0;
	/** World time the running timer ends at; negative = no timer. */
	float TimerEnd = -1.f;
	bool bFollowUpStarted = false;
	FOnArenaPuzzleSolved Solved;
};
