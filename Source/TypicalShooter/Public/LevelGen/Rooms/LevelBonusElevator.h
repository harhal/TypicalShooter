// A bonus elevator of an arena (LevelRooms R11, R14, ArenaPuzzles R9, LevelGenerationRules A3a): its puzzle solved
// (its state component gets power), the shaft's cab brings the boss to the door; the door opens, the boss steps out and the arena fights it. While
// the boss lives the exit is closed (the cab cannot leave); when it is dead the special reward appears in the elevator and
// its exit opens. Server only.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelBonusElevator.generated.h"

class AItemsContainer;
class ALevelDoor;
class ALevelElevatorCab;
class ALevelExit;
class ULevelStateComponent;
class ULootTable;
class UStateIndicatorComponent;

UENUM()
enum class ELevelBonusElevatorState : uint8
{
	/** Waits for its puzzle to be solved. */
	Waiting,
	/** Its puzzle is solved: the cab brings the boss to the door. */
	Arriving,
	/** The boss fight goes on. */
	Launched,
	/** The boss is dead: the reward is there and the exit leads on. */
	Open,
};

UCLASS()
class TYPICALSHOOTER_API ALevelBonusElevator : public AActor
{
	GENERATED_BODY()

public:
	ALevelBonusElevator();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	// Set by the builder before FinishSpawning.
	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TObjectPtr<ALevelArena> Arena;

	/** The elevator's cell, where a player starts the descent. */
	FLevelCell Cell;
	FLevelRoomGeometry Geometry;

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TObjectPtr<ALevelDoor> Door;

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TObjectPtr<ALevelExit> Exit;

	/** The shaft's cab: waits at the far end until the puzzle is solved. */
	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TObjectPtr<ALevelElevatorCab> Cab;

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TSubclassOf<AEnemyCharacter> BossClass;

	/** The special reward: its exit gives it out (no point). */
	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	FLevelArenaReward Reward;

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TObjectPtr<const ULootTable> LootTable;

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator", meta = (ClampMin = 1, ClampMax = 100))
	int32 LootLevel = 1;

	ELevelBonusElevatorState GetState() const { return State; }
	AItemsContainer* GetRewardContainer() const { return RewardContainer; }

	/** Powered (its puzzle solved), it calls the cab with the boss; the cab at the door, it powers the door (TileStates R20, R21). */
	ULevelStateComponent* GetStates() const { return States; }

	/** Powers the exit for good once the boss is beaten (TileStates R18). */
	ULevelStateComponent* GetBossPower() const { return BossPower; }

	/** Lamp row in the elevator, facing its door (StateIndicators R6). */
	UStateIndicatorComponent* GetIndicator() const { return Lamps; }

	/** The waves of the fight the cab brings: the boss alone. */
	TArray<FEnemyWave> GetFightWaves() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Powered: the cab brings the boss. */
	void CallCab();
	/** The cab is at the door: it opens, the boss steps out (once the arena is free). */
	void OnCabArrived();
	void Launch();
	void OnArenaFightOver(ALevelArena* Over);
	void OpenElevator();
	void SetState(ELevelBonusElevatorState InState);
	/** Server: turns the elevator to face its door (the lamp row then lies across the doorway). */
	void FaceDoor();

	UFUNCTION()
	void OnRep_State();

	UPROPERTY(VisibleAnywhere, Category = "Bonus Elevator")
	TObjectPtr<UStateIndicatorComponent> Lamps;

	UPROPERTY(VisibleAnywhere, Category = "Bonus Elevator")
	TObjectPtr<ULevelStateComponent> States;

	UPROPERTY(VisibleAnywhere, Category = "Bonus Elevator")
	TObjectPtr<ULevelStateComponent> BossPower;

	UPROPERTY(Transient)
	TObjectPtr<AItemsContainer> RewardContainer;

	UPROPERTY(ReplicatedUsing = OnRep_State)
	ELevelBonusElevatorState State = ELevelBonusElevatorState::Waiting;

	/** Lamp row height above the elevator floor: over the doorway. */
	static constexpr float LampHeight = 350.f;

	/** Players are sensed this often. */
	static constexpr float SenseInterval = 0.25f;
};
