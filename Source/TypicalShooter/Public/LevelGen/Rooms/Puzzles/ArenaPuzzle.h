// Arena puzzle data (ArenaPuzzles R2-R4, R10): trigger / puzzle kinds, difficulty, follow-up, effort.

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

	/** Effort of its hardest trigger (ULevelStateComponent::Effort), read from the picked prefabs by the builder. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	int32 TriggerEffort = 1;
};

/** What a puzzle adds to the effort of its hardest trigger (TileStates R14, R15). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FArenaPuzzleEfforts
{
	GENERATED_BODY()

	/** More than one trigger to count. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effort", meta = (ClampMin = 0))
	int32 Several = 1;

	/** Against the clock. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effort", meta = (ClampMin = 0))
	int32 Timed = 1;

	/** A follow-up wave. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effort", meta = (ClampMin = 0))
	int32 Wave = 1;

	/** A follow-up boss; also the boss of a bonus elevator, beaten on top of its puzzle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effort", meta = (ClampMin = 0))
	int32 Boss = 1;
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
	/** A trigger puzzle that found no slots for any trigger (LevelGenerationRules B9). */
	TYPICALSHOOTER_API bool HasNoTriggers(const FArenaPuzzleSpec& Spec);
	/**
	 * Kind for an arena that already has a button puzzle (R12): a button kind becomes one with targets or destructible
	 * objects, single / several and timed / not as before (Variant picks between the fitting ones); others unchanged.
	 */
	TYPICALSHOOTER_API EArenaPuzzleKind WithoutButtons(EArenaPuzzleKind Kind, int32 Variant);

	/** Effort of solving it: its hardest trigger's + Extra for several triggers, the timer and the follow-up (TileStates R14). */
	TYPICALSHOOTER_API int32 GetEffort(const FArenaPuzzleSpec& Spec, const FArenaPuzzleEfforts& Extra);
}
