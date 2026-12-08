// What the lamps of an arena puzzle show (ArenaPuzzles R8): a lamp per trigger lit when counted, blinking faster as a
// timer runs out; a last lamp for the follow-up fight, blinking during it; all lit when solved. Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "ArenaPuzzleLamps.generated.h"

UENUM(BlueprintType)
enum class EArenaLampState : uint8
{
	Off,
	On,
	Blinking,
};

/** The replicated progress of a live puzzle: all the lamps need. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FArenaPuzzleProgress
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Puzzle")
	EArenaPuzzleState State = EArenaPuzzleState::Waiting;

	UPROPERTY(BlueprintReadOnly, Category = "Puzzle")
	int32 Counted = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Puzzle")
	int32 Triggers = 0;

	/** A follow-up fight comes after the triggers: one more lamp. */
	UPROPERTY(BlueprintReadOnly, Category = "Puzzle")
	bool bFollowUp = false;

	UPROPERTY(BlueprintReadOnly, Category = "Puzzle")
	float TimeLimit = 0.f;

	/** Server world time the running timer ends at; negative = none runs. */
	UPROPERTY(BlueprintReadOnly, Category = "Puzzle")
	float TimerEnd = -1.f;

	bool IsTiming() const { return TimerEnd >= 0.f; }
};

namespace ArenaPuzzleLamps
{
	/** Seconds between blinks of a follow-up lamp. */
	constexpr float FollowUpInterval = 0.5f;
	/** Blink interval with the whole time left / with none left. */
	constexpr float SlowInterval = 0.6f;
	constexpr float FastInterval = 0.08f;

	/** Triggers lamps, then the follow-up lamp if any. */
	TYPICALSHOOTER_API TArray<EArenaLampState> GetStates(const FArenaPuzzleProgress& Progress);
	/** Blink interval of the counted lamps of a timed puzzle: shorter as TimeLeft goes to 0. */
	TYPICALSHOOTER_API float GetBlinkInterval(float TimeLeft, float TimeLimit);
	/** Whether a lamp in State is lit at Time with blink Interval (a blinking lamp: on for the first half of each period). */
	TYPICALSHOOTER_API bool IsLit(EArenaLampState State, float Interval, float Time);
}
