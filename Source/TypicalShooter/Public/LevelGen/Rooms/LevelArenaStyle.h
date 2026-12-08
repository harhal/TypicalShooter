// Arena style (Run R12-R14): what an arena fights with — a pool of enemies bought with a level-dependent wave budget.
// Visual theme and decor are added by later iterations.

#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"
#include "LevelArenaStyle.generated.h"

class AEnemyCharacter;

/** An enemy an arena style can field. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelArenaEnemy
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena")
	TSubclassOf<AEnemyCharacter> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena", meta = (ClampMin = 0))
	float Weight = 1.f;

	/** Share of the wave budget one such enemy takes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena", meta = (ClampMin = 0.1))
	float Cost = 1.f;

	/** Available from this level on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena", meta = (ClampMin = 1, ClampMax = 100))
	int32 MinLevel = 1;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelArenaStyle : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	ULevelArenaStyle();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies")
	TArray<FLevelArenaEnemy> Enemies;

	/** A fight has MinWaves-MaxWaves waves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies", meta = (ClampMin = 1))
	int32 MinWaves = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies", meta = (ClampMin = 1))
	int32 MaxWaves = 3;

	/** X = level, Y = budget of one wave (sum of enemy costs). Empty curve = 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies")
	FRuntimeFloatCurve WaveBudget;

	/** A wave never has more enemies than this, whatever the budget. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies", meta = (ClampMin = 1))
	int32 MaxEnemiesPerWave = 12;

	float GetWaveBudget(int32 Level) const;
};
