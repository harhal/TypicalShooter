// An arena of a layered level (LevelRooms R9, R10): a player entering it starts the fight - its doors lock, a wave
// spawner plays its waves on its cells; when they are dead the doors unlock and, the first time, its rewards appear and
// its secret walls open. A bonus elevator starts a second fight (the boss) through StartFight. Server only.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "ItemsContainer.h"
#include "LevelGen/Rooms/LevelCell.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelArena.generated.h"

class AItemsContainer;
class ULevelRewardPointComponent;
class ALevelArena;
class ALevelDoor;
class ULevelStateComponent;
class ULevelArenaStyle;
class ULootTable;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnLevelArenaFightOver, ALevelArena*);

/** A reward the arena has its point give out: after its first fight or with ActivateReward. */
USTRUCT()
struct TYPICALSHOOTER_API FLevelArenaReward
{
	GENERATED_BODY()

	/** Where it is given out (a reward point tile, a core, a cab). */
	UPROPERTY()
	TObjectPtr<ULevelRewardPointComponent> Point;

	/** Rarity rank (index into the loot table's rarities). */
	UPROPERTY()
	int32 Quality = 0;

	UPROPERTY()
	int32 Seed = 1;

	FVector GetLocation() const;

	/** The point gives the reward out; nullptr without a point. */
	AItemsContainer* Activate(const ULootTable* LootTable, int32 Level, const FText& DisplayName) const;
};

UENUM()
enum class ELevelArenaState : uint8
{
	Idle,
	Fighting,
	Cleared,
};

UCLASS()
class TYPICALSHOOTER_API ALevelArena : public AActor
{
	GENERATED_BODY()

public:
	ALevelArena();

	virtual void Tick(float DeltaSeconds) override;

	// Set by the builder before FinishSpawning.
	TArray<FLevelCell> Cells;
	/** Cells of its ramps (a two layer arena, LevelGenerationRules A5): no enemies appear there. */
	TArray<FLevelCell> RampCells;
	FLevelRoomGeometry Geometry;

	/** Spawn points of the tiles on its cells (LevelGenerationRules B6): enemies of a fight appear only there. */
	TArray<FTransform> SpawnPoints;

	/** Cells spawn tiles may stand on: Cells but the ramps. */
	TArray<FLevelCell> GetSpawnCells() const;

	/** The arena's style (Run R12); none = waves from the biome's pool. */
	UPROPERTY(EditAnywhere, Category = "Arena")
	TObjectPtr<const ULevelArenaStyle> Style;

	/**
	 * A corridor / normal room hosting a reward room's puzzle (LevelGenerationRules A7): no fight of its own - cleared from
	 * the start, its rewards there at once; only puzzle follow-ups fight here (Waves = their template), locking every door.
	 */
	UPROPERTY(EditAnywhere, Category = "Arena")
	bool bOnlyFollowUps = false;

	/** Waves of the first fight (entering the arena). */
	UPROPERTY(EditAnywhere, Category = "Arena")
	TArray<FEnemyWave> Waves;

	/** Doors that lock during fights. */
	UPROPERTY(EditAnywhere, Category = "Arena")
	TArray<TObjectPtr<ALevelDoor>> Doors;

	/** Other objects of its room a fight seals (TileStates R3): mechanisms, puzzle triggers. */
	UPROPERTY(EditAnywhere, Category = "Arena")
	TArray<TObjectPtr<ULevelStateComponent>> Objects;

	/** Secret walls that open after the first fight. */
	UPROPERTY(EditAnywhere, Category = "Arena")
	TArray<TObjectPtr<ALevelDoor>> SecretDoors;

	/** Given out once the first fight is won. */
	UPROPERTY(EditAnywhere, Category = "Arena")
	TArray<FLevelArenaReward> Rewards;

	UPROPERTY(EditAnywhere, Category = "Arena")
	TObjectPtr<const ULootTable> LootTable;

	UPROPERTY(EditAnywhere, Category = "Arena", meta = (ClampMin = 1, ClampMax = 100))
	int32 LootLevel = 1;

	UPROPERTY(EditAnywhere, Category = "Arena", meta = (ClampMin = 0))
	float FirstWaveDelay = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Arena", meta = (ClampMin = 0))
	float WaveDelay = 2.f;

	/** Level of the enemies of every fight here, the boss included (Run R8). */
	UPROPERTY(EditAnywhere, Category = "Arena", meta = (ClampMin = 1, ClampMax = 100))
	int32 EnemyLevel = 1;

	ELevelArenaState GetState() const { return State; }
	bool IsFighting() const { return State == ELevelArenaState::Fighting; }
	bool IsCleared() const { return State == ELevelArenaState::Cleared; }
	int32 GetFightsOver() const { return FightsOver; }

	/** Some non-enemy pawn stands on a cell of the arena. */
	bool IsPlayerInside() const;

	/** Starts a fight with InWaves (locks the doors); false while a fight goes on. With SpawnAt the enemies appear there
	    at once (a boss stepping out of a bonus elevator's cab), else on the arena's cells after FirstWaveDelay. */
	bool StartFight(const TArray<FEnemyWave>& InWaves, const FVector* SpawnAt = nullptr);

	/** After every fight, when its enemies are dead and the doors unlocked. */
	FOnLevelArenaFightOver& GetFightOverDelegate() { return FightOver; }

	/** Powers its targets once the first fight is won, for good (TileStates R9h): what waits for the arena to be cleared. */
	ULevelStateComponent* GetClearedPower() const { return ClearedPower; }

	AEnemyWaveSpawner* GetSpawner() const { return Spawner; }
	const TArray<TObjectPtr<AItemsContainer>>& GetRewardContainers() const { return RewardContainers; }

	/** Gives Reward out once its point's sources power it (TileStates R24). */
	void GiveWhenPowered(const FLevelArenaReward& Reward);

	/** Activates a reward now (a puzzle's, ArenaPuzzles R9); its container is destroyed with the arena. */
	AItemsContainer* ActivateReward(const FLevelArenaReward& Reward);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void OnSpawnerCleared();
	void FinishFight();
	/** The fight seals / releases the doors and the objects. */
	void SetSealed(bool bSealed);
	/** Its own rewards await the won first fight (TileStates R24). */
	void LinkRewards();

	UPROPERTY(VisibleAnywhere, Category = "Arena")
	TObjectPtr<ULevelStateComponent> ClearedPower;

	UPROPERTY(Transient)
	TObjectPtr<AEnemyWaveSpawner> Spawner;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AItemsContainer>> RewardContainers;

	ELevelArenaState State = ELevelArenaState::Idle;
	int32 FightsOver = 0;
	FOnLevelArenaFightOver FightOver;

	/** Players are sensed this often. */
	static constexpr float SenseInterval = 0.25f;
	/** Enemies spread over this share of the tile size around a spawn point, or StartFight's SpawnAt (within a cab). */
	static constexpr float SpawnAtSpreadShare = 0.1f;
};
