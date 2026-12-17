// A bonus elevator of an arena (LevelRooms R11, ArenaPuzzles R9, LevelGenerationRules A3a): a chain of power (TileStates
// R21). Its puzzle solved, the shaft's cab brings the boss to the door; arrived, it powers the door. The door opens for a
// player coming up to it: the boss steps out and the arena fights it, the door held open; beaten, it powers the exit, which
// gives the special reward out, and the door works like any other. Runs on the server.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelBonusElevator.generated.h"

class AItemsContainer;
class ALevelDoor;
class ALevelElevatorCab;
class ALevelExit;
class ULootTable;

UCLASS()
class TYPICALSHOOTER_API ALevelBonusElevator : public AActor
{
	GENERATED_BODY()

public:
	ALevelBonusElevator();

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

	/** Its boss is out and alive. */
	bool IsFightingBoss() const { return bBossOut && !BossPower->IsPowering(); }
	AItemsContainer* GetRewardContainer() const { return RewardContainer; }

	/** Powered (its puzzle solved), it calls the cab with the boss; the cab at the door, it powers the door (TileStates R20, R21). */
	ULevelStateComponent* GetStates() const { return States; }

	/** Powers the exit for good once the boss is beaten (TileStates R18). */
	ULevelStateComponent* GetBossPower() const { return BossPower; }

	/** The waves of the fight the cab brings: the boss alone. */
	TArray<FEnemyWave> GetFightWaves() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Powered: the cab brings the boss. */
	void CallCab();
	/** The cab is at the door: the boss waits for a player. */
	void OnCabArrived();
	/** The boss steps out, once the arena is free and a player has the door open. */
	void Launch();
	/** The door is open and a player is in its arena (or ran past the door): one behind a wall opens it too. */
	bool IsPlayerAtDoor() const;
	void OnArenaFightOver(ALevelArena* Over);
	void OnBossBeaten();
	/** Links the elevator to its door and the boss to the exit. */
	void LinkPower();

	UPROPERTY(VisibleAnywhere, Category = "Bonus Elevator")
	TObjectPtr<ULevelStateComponent> States;

	UPROPERTY(VisibleAnywhere, Category = "Bonus Elevator")
	TObjectPtr<ULevelStateComponent> BossPower;

	UPROPERTY(Transient)
	TObjectPtr<AItemsContainer> RewardContainer;

	bool bCabCalled = false;
	bool bBossOut = false;

	/** The arrived boss looks this often for a player at the door. */
	static constexpr float SenseInterval = 0.25f;
};
