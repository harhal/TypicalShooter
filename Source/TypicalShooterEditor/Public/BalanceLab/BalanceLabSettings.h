// How the balance lab counts and what it opens with: Project Settings -> Game -> Balance Lab. Its look: Balance Lab Look.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BalanceLab/BalanceAxis.h"
#include "BalanceLabSettings.generated.h"

class AEnemyCharacter;
class ATypicalShooterCharacter;
class ULootTable;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Balance Lab"))
class TYPICALSHOOTEREDITOR_API UBalanceLabSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const UBalanceLabSettings& Get() { return *GetDefault<UBalanceLabSettings>(); }

	/** Fights behind a point of the curve, fights in which the player does not answer, kills behind a number of shots. */
	UPROPERTY(Config, EditAnywhere, Category = "Accuracy", meta = (ClampMin = 1))
	int32 NumFights = 1;

	UPROPERTY(Config, EditAnywhere, Category = "Accuracy", meta = (ClampMin = 1))
	int32 NumSurvivalFights = 1;

	UPROPERTY(Config, EditAnywhere, Category = "Accuracy", meta = (ClampMin = 1))
	int32 NumKills = 1;

	/** The same seed gives the same numbers. */
	UPROPERTY(Config, EditAnywhere, Category = "Accuracy")
	int32 Seed = 0;

	/** What counts as bad or good luck: 0.1 = the unluckiest and the luckiest 1 of 10. */
	UPROPERTY(Config, EditAnywhere, Category = "Accuracy", meta = (ClampMin = 0, ClampMax = 1))
	float TailShare = 0.f;

	/** Health left by float rounding counts as none. */
	UPROPERTY(Config, EditAnywhere, Category = "Accuracy", meta = (ClampMin = 0))
	float HealthTolerance = 0.f;

	/** What has no pause of its own happens again on the next frame. */
	UPROPERTY(Config, EditAnywhere, Category = "Accuracy", meta = (ClampMin = 1, Units = "Hz"))
	float FrameRate = 1.f;

	/** Shorter damage and update intervals of the game are taken for this one. */
	UPROPERTY(Config, EditAnywhere, Category = "Accuracy", meta = (ClampMin = 0.001, Units = "s"))
	float MinInterval = 1.f;

	/** A longer fight is given up; a player who does not answer has survived. */
	UPROPERTY(Config, EditAnywhere, Category = "Accuracy", meta = (ClampMin = 0, Units = "s"))
	float MaxFightTime = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Accuracy", meta = (ClampMin = 0, Units = "s"))
	float MaxSurvivalTime = 0.f;

	/** A kill takes at most this many times the shots without crits (a negative Crit Damage). */
	UPROPERTY(Config, EditAnywhere, Category = "Accuracy", meta = (ClampMin = 1))
	int32 MaxShotsFactor = 1;

	/** A setup that clears fewer of its fights has lost, whatever the damage. */
	UPROPERTY(Config, EditAnywhere, Category = "Accuracy", meta = (ClampMin = 0, ClampMax = 1))
	float MinClearedShare = 0.f;

	/** About so many points of the axis have a spread of random setups. */
	UPROPERTY(Config, EditAnywhere, Category = "Accuracy", meta = (ClampMin = 1))
	int32 SpreadPoints = 1;

	/** What a curve can go along. Levels one by one: between two points a jump (an extra attack token) would put the limit a level too high. Accuracy not from 0: without a hit the fight never ends. */
	UPROPERTY(Config, EditAnywhere, Category = "Axes")
	TMap<EBalanceAxis, FBalanceAxisInfo> Axes;

	UPROPERTY(Config, EditAnywhere, Category = "Axes")
	TMap<EBalanceMeasure, FText> MeasureNames;

	/** Share of the player's projectiles that hit, of those hits in the head, of the enemies' hits that reach the player. */
	UPROPERTY(Config, EditAnywhere, Category = "First Fight", meta = (ClampMin = 0, ClampMax = 1))
	float PlayerAccuracy = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "First Fight", meta = (ClampMin = 0, ClampMax = 1))
	float HeadShare = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "First Fight", meta = (ClampMin = 0, ClampMax = 1))
	float EnemyAccuracy = 0.f;

	/** Enemies one grenade catches. */
	UPROPERTY(Config, EditAnywhere, Category = "First Fight", meta = (ClampMin = 1))
	int32 GrenadeTargets = 1;

	/** Without a character. */
	UPROPERTY(Config, EditAnywhere, Category = "First Fight", meta = (ClampMin = 1))
	float PlayerHealth = 1.f;

	/** From the death of a wave to the next one. */
	UPROPERTY(Config, EditAnywhere, Category = "First Fight", meta = (ClampMin = 0, Units = "s"))
	float WaveDelay = 0.f;

	/** What the window opens with; everything in it can be edited there. */
	UPROPERTY(Config, EditAnywhere, Category = "First Fight")
	TSoftClassPtr<ATypicalShooterCharacter> Character;

	UPROPERTY(Config, EditAnywhere, Category = "First Fight")
	TSoftClassPtr<AEnemyCharacter> Enemy;

	UPROPERTY(Config, EditAnywhere, Category = "First Fight", meta = (ClampMin = 1))
	int32 NumWaves = 1;

	UPROPERTY(Config, EditAnywhere, Category = "First Fight", meta = (ClampMin = 1))
	int32 EnemiesPerWave = 1;

	UPROPERTY(Config, EditAnywhere, Category = "First Fight", meta = (ClampMin = 1))
	int32 EnemyLevel = 1;

	/** Cells of the inventory: a hexagon of this radius. */
	UPROPERTY(Config, EditAnywhere, Category = "First Fight", meta = (ClampMin = 0))
	int32 GridRadius = 0;

	UPROPERTY(Config, EditAnywhere, Category = "Random Setups")
	TSoftObjectPtr<ULootTable> LootTable;

	/** Rolled items of a setup, on top of the starting ones. */
	UPROPERTY(Config, EditAnywhere, Category = "Random Setups", meta = (ClampMin = 1))
	int32 NumRandomItems = 1;

	/** Setups behind every point of the spread. */
	UPROPERTY(Config, EditAnywhere, Category = "Random Setups", meta = (ClampMin = 1))
	int32 NumRandomSetups = 1;

	/** A table may give nothing but junk: given up after so many rolls per item. */
	UPROPERTY(Config, EditAnywhere, Category = "Random Setups", meta = (ClampMin = 1))
	int32 RollsPerItem = 1;

	/** Random moves tried to lay the items out. */
	UPROPERTY(Config, EditAnywhere, Category = "Random Setups", meta = (ClampMin = 0))
	int32 NumMoves = 0;

	/** Chance of a move to swap an item with one left out, only to turn it, to put a receiver into its own slot; else it goes anywhere. */
	UPROPERTY(Config, EditAnywhere, Category = "Random Setups", meta = (ClampMin = 0, ClampMax = 1))
	float ReplaceChance = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Random Setups", meta = (ClampMin = 0, ClampMax = 1))
	float TurnChance = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Random Setups", meta = (ClampMin = 0, ClampMax = 1))
	float OwnSlotChance = 0.f;

	/** Worth of a working grenade or shield as a share of the weapon. */
	UPROPERTY(Config, EditAnywhere, Category = "Random Setups", meta = (ClampMin = 0))
	float AbilityWorth = 0.f;

	/** Left out of a blueprint's name in the table, in this order. */
	UPROPERTY(Config, EditAnywhere, Category = "Enemies")
	TArray<FString> EnemyNamePrefixes;

	float GetFrameTime() const { return 1.f / FrameRate; }

	/** Index of the last one of Num sorted results that Share of them takes. */
	static int32 GetIndexAt(const int32 Num, const float Share) { return FMath::Clamp(FMath::RoundToInt32(Num * Share) - 1, 0, Num - 1); }
};
