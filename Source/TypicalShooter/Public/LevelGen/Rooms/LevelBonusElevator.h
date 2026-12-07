// A bonus elevator of an arena (LevelRooms R11, R14): once its arena is cleared and all its mechanisms are active, the
// arena fights again (an extra wave, if any, then the boss); after that the elevator door opens, the special reward
// appears in the elevator and its exit opens. Server only.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelBonusElevator.generated.h"

class AItemsContainer;
class ALevelDoor;
class ALevelExit;
class ALevelMechanism;
class ULootTable;

UENUM()
enum class ELevelBonusElevatorState : uint8
{
	/** Waits for the arena to be cleared and the mechanisms to be powered. */
	Waiting,
	/** The boss fight goes on. */
	Launched,
	/** The boss is dead: the elevator is open and leads on. */
	Open,
};

UCLASS()
class TYPICALSHOOTER_API ALevelBonusElevator : public AActor
{
	GENERATED_BODY()

public:
	ALevelBonusElevator();

	// Set by the builder before FinishSpawning.
	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TObjectPtr<ALevelArena> Arena;

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TArray<TObjectPtr<ALevelMechanism>> Mechanisms;

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TObjectPtr<ALevelDoor> Door;

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TObjectPtr<ALevelExit> Exit;

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TSubclassOf<AEnemyCharacter> BossClass;

	/** Played before the boss; empty = none. */
	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TArray<FEnemyWave> ExtraWaves;

	/** The special reward, in the elevator. */
	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	FLevelArenaReward Reward;

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TObjectPtr<const ULootTable> LootTable;

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator", meta = (ClampMin = 1, ClampMax = 100))
	int32 LootLevel = 1;

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TSubclassOf<AItemsContainer> ContainerClass;

	ELevelBonusElevatorState GetState() const { return State; }
	AItemsContainer* GetRewardContainer() const { return RewardContainer; }

	/** The waves of the boss fight: the extra waves, then the boss alone. */
	TArray<FEnemyWave> GetFightWaves() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void TryLaunch();
	void OnArenaFightOver(ALevelArena* Over);
	void OpenElevator();

	UPROPERTY(Transient)
	TObjectPtr<AItemsContainer> RewardContainer;

	ELevelBonusElevatorState State = ELevelBonusElevatorState::Waiting;
};
