// A block's puzzles fitted to the trigger slots its tiles have (LevelGenerationRules B8): rolled by the generator, adapted
// by the builder once the tiles are known. Pure: no world.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "LevelGen/Rooms/Puzzles/PuzzleSlotPlan.h"

namespace ArenaPuzzleFit
{
	/** The kind of the same form (one / all / timed) with Trigger's triggers; the nearest form if Trigger has none. */
	TYPICALSHOOTER_API EArenaPuzzleKind WithTrigger(EArenaPuzzleKind Kind, EArenaTriggerKind Trigger);

	/**
	 * Trigger kinds to try for a puzzle, in order: its own, then the kinds no other puzzle of the block uses, then the used
	 * ones; never a second button puzzle (ArenaPuzzles R12).
	 */
	TYPICALSHOOTER_API TArray<EArenaTriggerKind> GetTriggerOrder(EArenaTriggerKind Own, const TArray<EArenaTriggerKind>& UsedByOthers);

	/**
	 * Specs fitted in order (mechanism puzzles kept): the first trigger kind of GetTriggerOrder for which the slots
	 * (PuzzleSlotPlanner, decor swaps included, after the earlier puzzles' picks) hold a trigger; as many triggers as they
	 * hold, at most the rolled count; a timed one's limit is TimePerTrigger per trigger. No slot for any kind: count 0.
	 * Random is copied: the dry runs leave the caller's stream as it was.
	 */
	TYPICALSHOOTER_API TArray<FArenaPuzzleSpec> Fit(const TArray<FArenaPuzzleSpec>& Specs, const TArray<FPuzzleSlotCarrier>& Carriers,
		const TArray<FPuzzleSlotDecorOption>& Options, float TimePerTrigger, FRandomStream Random);
}
