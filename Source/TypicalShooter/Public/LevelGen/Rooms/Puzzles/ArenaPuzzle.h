// Arena puzzle data (ArenaPuzzles R2-R4, R10): trigger / puzzle kinds, difficulty, follow-up, reward rarity step.

#pragma once

#include "CoreMinimal.h"
#include "ArenaPuzzle.generated.h"

/** What counts a trigger (ArenaPuzzles R2). */
UENUM(BlueprintType)
enum class EArenaTriggerKind : uint8
{
	/** Counted when a shot hits it. */
	Target,
	/** Counted when destroyed. */
	Destructible,
	/** Counted on interaction (E). */
	Button,
	/** Counted when a soul is put into it (ALevelMechanism). */
	Mechanism,
};

/** Puzzle kinds (ArenaPuzzles R3). */
UENUM(BlueprintType)
enum class EArenaPuzzleKind : uint8
{
	PressButton,
	DestroyObject,
	HitTarget,
	PressAllButtons,
	DestroyAllObjects,
	HitAllTargetsTimed,
	PressAllButtonsTimed,
	PowerMechanisms,
};

UENUM(BlueprintType)
enum class EArenaPuzzleDifficulty : uint8
{
	VeryEasy,
	Easy,
	Medium,
	Hard,
};

/** What has to be beaten after all triggers are counted (ArenaPuzzles R4). */
UENUM(BlueprintType)
enum class EArenaPuzzleFollowUp : uint8
{
	None,
	Wave,
	Boss,
};

/** Progress of a live puzzle (ArenaPuzzles R5-R7). */
UENUM(BlueprintType)
enum class EArenaPuzzleState : uint8
{
	/** Its arena is not cleared yet. */
	Waiting,
	/** Counting triggers. */
	Active,
	/** All triggers counted, the follow-up fight goes on. */
	FollowUp,
	Solved,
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

/** Rarity ranks a puzzle adds to its reward (ArenaPuzzles R10): by difficulty, plus its follow-up fight. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FArenaPuzzleRewardSteps
{
	GENERATED_BODY()

	/** Very easy and easy puzzles. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rarity", meta = (ClampMin = 0))
	int32 Easy = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rarity", meta = (ClampMin = 0))
	int32 Medium = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rarity", meta = (ClampMin = 0))
	int32 Hard = 3;

	/** Added for a follow-up wave. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rarity", meta = (ClampMin = 0))
	int32 Wave = 1;

	/** Added for a follow-up boss, a bonus elevator's one too. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rarity", meta = (ClampMin = 0))
	int32 Boss = 2;
};

namespace ArenaPuzzles
{
	constexpr int32 NumKinds = static_cast<int32>(EArenaPuzzleKind::PowerMechanisms) + 1;

	TYPICALSHOOTER_API EArenaTriggerKind GetTriggerKind(EArenaPuzzleKind Kind);
	TYPICALSHOOTER_API EArenaPuzzleDifficulty GetDifficulty(EArenaPuzzleKind Kind);
	/** The first counted trigger starts a timer (ArenaPuzzles R6). */
	TYPICALSHOOTER_API bool IsTimed(EArenaPuzzleKind Kind);
	/** Exactly one trigger; the others have several ("all ..."). */
	TYPICALSHOOTER_API bool IsSingle(EArenaPuzzleKind Kind);
	/** A trigger puzzle that found no slots for any trigger (LevelGenerationRules B9); mechanism puzzles always have theirs. */
	TYPICALSHOOTER_API bool HasNoTriggers(const FArenaPuzzleSpec& Spec);
	/**
	 * Kind for an arena that already has a button puzzle (R12): a button kind becomes one with targets or destructible
	 * objects, single / several and timed / not as before (Variant picks between the fitting ones); others unchanged.
	 */
	TYPICALSHOOTER_API EArenaPuzzleKind WithoutButtons(EArenaPuzzleKind Kind, int32 Variant);

	/** Rarity ranks above the arena's base (R10): the step of the kind's difficulty + of the follow-up. */
	TYPICALSHOOTER_API int32 GetRewardStep(EArenaPuzzleKind Kind, EArenaPuzzleFollowUp FollowUp,
		const FArenaPuzzleRewardSteps& Steps = FArenaPuzzleRewardSteps());
	/** Base + GetRewardStep, at most MaxQuality (the loot table's highest rarity rank). */
	TYPICALSHOOTER_API int32 GetRewardQuality(int32 BaseQuality, EArenaPuzzleKind Kind, EArenaPuzzleFollowUp FollowUp, int32 MaxQuality);
}
