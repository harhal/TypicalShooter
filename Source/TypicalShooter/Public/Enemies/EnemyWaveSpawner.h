// Spawns enemies in waves (server): the first wave after FirstWaveDelay, each next one WaveDelay after the whole current
// wave died; after the last wave the list repeats, or (bLoopWaves off) the spawner is cleared. Enemies that do not fight in
// the group (bFightsInGroup off) are companions of a wave: nobody waits for their death (BloodAndLeech R10a).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "EnemyWaveSpawner.generated.h"

class AEnemyCharacter;
class UCapsuleComponent;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FEnemyWaveEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave")
	TSubclassOf<AEnemyCharacter> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave", meta = (ClampMin = 1))
	int32 Count = 1;

	/** No more of this class live at once among this spawner's enemies (its arena's, see GiveCompanions); 0 = no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave", meta = (ClampMin = 0))
	int32 MaxAlive = 0;

	/** Comes in the place of each one beyond MaxAlive; none = the place stays empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave")
	TSubclassOf<AEnemyCharacter> Substitute;

	/** MaxAlive counts everyone of the class on the level, those left by other fights included. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave")
	bool bLimitOnWholeLevel = false;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FEnemyWave
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave")
	TArray<FEnemyWaveEntry> Enemies;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEnemyWaveStarted, int32, WaveIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEnemyWavesCleared);
DECLARE_MULTICAST_DELEGATE(FOnEnemyWavesCleared);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnWaveEnemySpawned, AEnemyCharacter&);

UCLASS()
class TYPICALSHOOTER_API AEnemyWaveSpawner : public AActor
{
	GENERATED_BODY()

public:
	AEnemyWaveSpawner();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Waves")
	TArray<FEnemyWave> Waves;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Waves", meta = (ClampMin = 0))
	float FirstWaveDelay = 0.f;

	/** Pause between the death of the last enemy of a wave and the next wave. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Waves", meta = (ClampMin = 0))
	float WaveDelay = 0.f;

	/** false: after the last wave died the spawner is cleared (OnAllWavesCleared) instead of starting over. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Waves")
	bool bLoopWaves = true;

	/** Enemies appear at these actors in turn; else around SpawnLocations; else around the spawner. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn")
	TArray<TObjectPtr<AActor>> SpawnPoints;

	/** Without SpawnPoints: enemies appear at random points within SpawnRadius around these, in turn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TArray<FVector> SpawnLocations;

	/** Random spread around a spawn location (or the spawner). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = 0))
	float SpawnRadius = 0.f;

	/** Level of the spawned enemies (AEnemyCharacter::SetEnemyLevel, Run R8). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = 1, ClampMax = 100))
	int32 EnemyLevel = 1;

	UPROPERTY(BlueprintAssignable, Category = "Waves")
	FEnemyWaveStarted OnWaveStarted;

	/** Once, when the last wave died (bLoopWaves off); a spawner without waves is cleared after FirstWaveDelay. */
	UPROPERTY(BlueprintAssignable, Category = "Waves")
	FEnemyWavesCleared OnAllWavesCleared;

	FOnEnemyWavesCleared& GetAllWavesClearedDelegate() { return AllWavesCleared; }

	/** An enemy of a wave stands there; not for the summoned ones. */
	FOnWaveEnemySpawned& GetEnemySpawnedDelegate() { return EnemySpawned; }

	UFUNCTION(BlueprintPure, Category = "Waves")
	bool IsCleared() const { return bCleared; }

	/** Index in Waves of the current wave; -1 before the first one. */
	UFUNCTION(BlueprintPure, Category = "Waves")
	int32 GetWaveIndex() const { return WaveIndex; }

	UFUNCTION(BlueprintPure, Category = "Waves")
	int32 GetWavesStarted() const { return WavesStarted; }

	UFUNCTION(BlueprintPure, Category = "Waves")
	int32 GetAliveCount() const { return Alive.Num(); }

	/** The living companions are the caller's from now on: they outlive this spawner. */
	TArray<TWeakObjectPtr<AEnemyCharacter>> TakeCompanions() { return MoveTemp(Companions); }

	/** Left by earlier fights of the same place: this spawner's from now on, its limits count them. */
	void GiveCompanions(TArray<TWeakObjectPtr<AEnemyCharacter>>&& Left) { Companions.Append(MoveTemp(Left)); }

	/** Console variable TypicalShooter.Enemies.Waves: 0 = spawners that begin play start no waves (tests, debugging). */
	static bool AreWavesEnabled();
	static void SetWavesEnabled(bool bEnabled);

protected:
	virtual void BeginPlay() override;
	/** A destroyed spawner takes its living enemies along (a generated level being rebuilt). */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ScheduleNextWave(float Delay);
	void StartNextWave();
	/** The current wave is dead (or nothing spawned): the next wave, or cleared after the last one without looping. */
	void OnWaveOver();
	bool IsLastWave() const { return !bLoopWaves && WaveIndex + 1 >= Waves.Num(); }
	void MarkCleared();
	void SpawnEnemy(TSubclassOf<AEnemyCharacter> EnemyClass);
	/** Another of the entry's class may live here, or on the level (bLimitOnWholeLevel). */
	bool IsBelowLimit(const FEnemyWaveEntry& Entry) const;
	/** Count Enemy in the current wave (spawned here or summoned by one of the wave). */
	void Track(AEnemyCharacter* Enemy);
	void OnEnemySummoned(AEnemyCharacter* Summoner, AEnemyCharacter* Minion);
	/** Spawn location (capsule centre): the next spawn point, or a random point with room for Capsule in SpawnRadius
	 *  around the next spawn location (or the spawner). */
	FVector PickSpawnLocation(const UCapsuleComponent& Capsule);
	/** No level geometry at Location, nor (bAvoidPawns) another pawn. */
	bool HasRoomFor(const UCapsuleComponent& Capsule, const FVector& Location, bool bAvoidPawns) const;

	void OnEnemyGone(AEnemyCharacter* Enemy);

	/** An enemy destroyed without dying (level unload, editor) also leaves the wave. */
	UFUNCTION()
	void OnEnemyEndPlay(AActor* Actor, EEndPlayReason::Type Reason);

	UPROPERTY(Transient)
	TArray<TObjectPtr<AEnemyCharacter>> Alive;

	TArray<TWeakObjectPtr<AEnemyCharacter>> Companions;

	FOnEnemyWavesCleared AllWavesCleared;
	FOnWaveEnemySpawned EnemySpawned;
	bool bCleared = false;
	int32 WaveIndex = -1;
	int32 WavesStarted = 0;
	int32 NextSpawnPoint = 0;
	int32 NextSpawnLocation = 0;
	FTimerHandle WaveTimer;
	FRandomStream Random;
};
