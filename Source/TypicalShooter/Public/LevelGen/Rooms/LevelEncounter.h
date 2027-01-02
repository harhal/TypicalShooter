// Encounter (BiomeSettings R6a, Run R11, R13): the enemies of a fight — a pool bought with a level-dependent wave budget.
// A room style points at one; several styles may share it.

#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"
#include "LevelEncounter.generated.h"

class AEnemyCharacter;
class URecyclingStationType;

/** An enemy an encounter can field. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelEncounterEnemy
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	TSubclassOf<AEnemyCharacter> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = 0))
	float Weight = 1.f;

	/** Share of the wave budget one such enemy takes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = 0.1))
	float Cost = 1.f;

	/** Available from this level on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = 1, ClampMax = 100))
	int32 MinLevel = 1;

	/** No more of them live in one arena at once, another enemy of the encounter takes the place; 0 = no limit. Required for
	 *  one that does not fight in the group: a wave does not wait for its death (ServiceRobots R12). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = 0))
	int32 MaxAlive = 0;
};

/** Comes with every wave beside its budget and does not fight in the group: nobody waits for its death (BloodAndLeech R10a). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelEncounterCompanion
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	TSubclassOf<AEnemyCharacter> EnemyClass;

	/** With each wave. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = 1))
	int32 Count = 1;

	/** Comes from this level on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = 1, ClampMax = 100))
	int32 MinLevel = 1;

	/** No more of them live on the level at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = 1))
	int32 MaxAlive = 1;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelEncounter : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	TArray<FLevelEncounterEnemy> Enemies;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	TArray<FLevelEncounterCompanion> Companions;

	/** One of each kind stands by the arena of this fight, its service robots bring their cargo there (ServiceRobots R6). It
	 *  stands in the nearest corner chamfer: the corridor style's set has the tile and the station (LevelRoomStations). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	TArray<TObjectPtr<const URecyclingStationType>> Stations;

	/** A fight has MinWaves-MaxWaves waves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = 1))
	int32 MinWaves = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = 1))
	int32 MaxWaves = 1;

	/** X = level, Y = budget of one wave (sum of enemy costs). Empty curve = 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter")
	FRuntimeFloatCurve WaveBudget;

	/** A wave never has more enemies than this, whatever the budget. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Encounter", meta = (ClampMin = 1))
	int32 MaxEnemiesPerWave = 1;

	float GetWaveBudget(int32 Level) const;

#if WITH_EDITOR
	/** Has enemies, a wave budget and a range of waves that makes sense. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
