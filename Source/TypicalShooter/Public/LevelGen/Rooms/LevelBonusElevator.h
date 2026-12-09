// A bonus elevator of an arena (LevelRooms R11, R14, ArenaPuzzles R9): its puzzle opens the elevator door (Unlock); a
// player stepping into the elevator "descends" and the boss comes (for now the arena fights the boss: there is no room
// below yet); when the boss is dead the special reward appears in the elevator and its exit opens. Server only.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelBonusElevator.generated.h"

class AItemsContainer;
class ALevelDoor;
class ALevelExit;
class ULootTable;
class UStateIndicatorComponent;

UENUM()
enum class ELevelBonusElevatorState : uint8
{
	/** Waits for its puzzle to be solved. */
	Waiting,
	/** Open: waits for a player to step in. */
	Ready,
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

	UPROPERTY(EditAnywhere, Category = "Bonus Elevator")
	TSubclassOf<AEnemyCharacter> BossClass;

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

	/** Lamp row in the elevator, facing its door (StateIndicators R6). */
	UStateIndicatorComponent* GetIndicator() const { return Lamps; }

	/** The waves of the fight after the descent: the boss alone. */
	TArray<FEnemyWave> GetFightWaves() const;

	/** Its puzzle is solved: the door opens and the elevator waits for a player. */
	void Unlock();

	/** Some non-enemy pawn stands in the elevator. */
	bool IsPlayerInside() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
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

	UPROPERTY(Transient)
	TObjectPtr<AItemsContainer> RewardContainer;

	UPROPERTY(ReplicatedUsing = OnRep_State)
	ELevelBonusElevatorState State = ELevelBonusElevatorState::Waiting;

	/** Lamp row height above the elevator floor: over the doorway. */
	static constexpr float LampHeight = 350.f;

	/** Players are sensed this often. */
	static constexpr float SenseInterval = 0.25f;
};
