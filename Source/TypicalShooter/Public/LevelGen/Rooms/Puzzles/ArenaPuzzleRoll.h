// Rolls the puzzle that opens an above-base arena reward (ArenaPuzzles R3, R4, R11). Pure: all randomness from the stream.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "ArenaPuzzleRoll.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FArenaPuzzleKindWeight
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	EArenaPuzzleKind Kind = EArenaPuzzleKind::PressButton;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle", meta = (ClampMin = 0))
	float Weight = 1.f;
};

/** Which puzzles one kind of reward gets and how often they continue with a fight. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FArenaPuzzleChances
{
	GENERATED_BODY()

	/** Weighted puzzle kinds; none with a positive weight = PressButton. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	TArray<FArenaPuzzleKindWeight> Kinds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle", meta = (ClampMin = 0, ClampMax = 1))
	float WaveChance = 0.f;

	/** Ignored for a bonus elevator: its boss waits below anyway. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle", meta = (ClampMin = 0, ClampMax = 1))
	float BossChance = 0.f;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FArenaPuzzleRollParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	FArenaPuzzleChances UpgradedReward;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	FArenaPuzzleChances SecretRoom;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	FArenaPuzzleChances BonusElevator;

	/** Triggers of an "all ..." puzzle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle", meta = (ClampMin = 1))
	int32 MinTriggers = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle", meta = (ClampMin = 1))
	int32 MaxTriggers = 4;

	/** Mechanisms of a PowerMechanisms puzzle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle", meta = (ClampMin = 1))
	int32 MinMechanisms = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle", meta = (ClampMin = 1))
	int32 MaxMechanisms = 3;

	/** A timed puzzle's time limit = this x its trigger count. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle", meta = (ClampMin = 0, Units = "s"))
	float TimePerTrigger = 6.f;

	const FArenaPuzzleChances& GetChances(ELevelRewardKind Reward) const;
};

/** A rolled puzzle. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FArenaPuzzleSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	EArenaPuzzleKind Kind = EArenaPuzzleKind::PressButton;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	int32 TriggerCount = 1;

	/** Seconds from the first counted trigger; 0 = not timed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	float TimeLimit = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	EArenaPuzzleFollowUp FollowUp = EArenaPuzzleFollowUp::None;
};

namespace ArenaPuzzles
{
	/**
	 * Kind by weight from Params.GetChances(Reward); trigger count 1 / MinTriggers-MaxTriggers / MinMechanisms-MaxMechanisms;
	 * time limit for timed kinds; follow-up: boss with BossChance (never for an Elevator), else wave with WaveChance.
	 * Always draws the same numbers of values from the stream.
	 */
	TYPICALSHOOTER_API FArenaPuzzleSpec Roll(const FArenaPuzzleRollParams& Params, ELevelRewardKind Reward, FRandomStream& Random);
}
