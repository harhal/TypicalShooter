// What a curve of the balance lab goes along and what it shows (BalanceLab R0d, R20-R23).

#pragma once

#include "CoreMinimal.h"
#include "BalanceAxis.generated.h"

struct FEnemyWave;

UENUM()
enum class EBalanceAxis : uint8
{
	EnemyLevel,
	/** Enemies of every wave, its mix kept. */
	EnemyCount,
	/** The enemies stay at the preset's level. */
	LootLevel,
	/** Loot of the enemies' level: does the player keep up? */
	BothLevels,
	/** Levels the loot is behind the preset's enemy level. */
	LootLag,
	Accuracy,
	EnemyAccuracy,
	Num UMETA(Hidden)
};

UENUM()
enum class EBalanceMeasure : uint8
{
	/** Of the whole fight, against the player's health. */
	Damage,
	/** Of the first enemy of the first wave, every shot hitting, crits on average. */
	BodyShotsToKill,
	HeadShotsToKill,
	TimeToKill,
	/** Under the first enemies of the first wave, as many as the wave has; the player does not answer. */
	TimeToDeath,
	Num UMETA(Hidden)
};

/** An axis of the chart, set up in UBalanceLabSettings. */
USTRUCT()
struct TYPICALSHOOTEREDITOR_API FBalanceAxisInfo
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Axis")
	FText Name;

	UPROPERTY(Config, EditAnywhere, Category = "Axis")
	float From = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Axis")
	float To = 1.f;

	UPROPERTY(Config, EditAnywhere, Category = "Axis", meta = (ClampMin = 0.001))
	float Step = 1.f;

	/** Between two labels. */
	UPROPERTY(Config, EditAnywhere, Category = "Axis", meta = (ClampMin = 0.001))
	float Tick = 1.f;

	/** More of it makes the fight easier. */
	UPROPERTY(Config, EditAnywhere, Category = "Axis")
	bool bEasier = false;

	UPROPERTY(Config, EditAnywhere, Category = "Axis")
	bool bPercent = false;

	int32 GetNumPoints() const { return FMath::RoundToInt32((To - From) / Step) + 1; }
	float GetX(const int32 Point) const { return From + Point * Step; }
	/** The last point still won at a crossing X. */
	float GetHeld(float Crossing) const;
	FText Format(float X) const;
};

namespace BalanceAxes
{
	TYPICALSHOOTEREDITOR_API FBalanceAxisInfo Get(EBalanceAxis Axis);
	TYPICALSHOOTEREDITOR_API FText GetName(EBalanceMeasure Measure);
	/** With one decimal at most. */
	TYPICALSHOOTEREDITOR_API FText FormatValue(float Value);

	/** Wave with Count enemies in the same mix. */
	TYPICALSHOOTEREDITOR_API FEnemyWave Resize(const FEnemyWave& Wave, int32 Count);
}
