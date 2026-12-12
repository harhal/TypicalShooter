// Which tile slots an arena's puzzle triggers take, and which decor is swapped for decor with slots when they are short
// (PuzzleSlots R7, R8). Pure: no world.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelCell.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "LevelGen/Tiles/LevelTriggerSlots.h"

/** A placed tile of the arena that may carry slots: decor, a pillar or a wall niche. */
struct TYPICALSHOOTER_API FPuzzleSlotCarrier
{
	/** Where the tile's prefab stands. */
	FTransform Transform;
	/** Its slots, in its prefab's frame. */
	TArray<FLevelTileTriggerSlot> Slots;
	/** The arena cell it belongs to (triggers are spread over cells). */
	FLevelCell Cell;
	/** Decor may be swapped for another decor tile with slots (R8). */
	bool bDecor = false;
};

/** A decor tile the plan may put in a decor carrier's place. */
struct TYPICALSHOOTER_API FPuzzleSlotDecorOption
{
	TArray<FLevelTileTriggerSlot> Slots;
	float Weight = 1.f;
};

/** Triggers one puzzle needs. */
struct TYPICALSHOOTER_API FPuzzleSlotNeed
{
	EArenaTriggerKind Kind = EArenaTriggerKind::Button;
	int32 Count = 1;
};

/** A trigger's place: in the world, on which carrier. */
struct TYPICALSHOOTER_API FPuzzleSlotPick
{
	FTransform Transform;
	int32 Carrier = INDEX_NONE;
};

struct TYPICALSHOOTER_API FPuzzleSlotPlan
{
	/** Decor carriers swapped for an option: carrier index -> option index. */
	TMap<int32, int32> Swapped;
	/** By need: the slots its triggers take (fewer than asked only if even swapping could not give enough). */
	TArray<TArray<FPuzzleSlotPick>> Triggers;
};

namespace PuzzleSlotPlanner
{
	/**
	 * For each need in order: the free slots taking its kind, spread over the cells (the cell with the fewest triggers
	 * first, ties at random); if short, decor carriers none of whose slots is taken are swapped for options with a slot
	 * of that kind (by weight). A slot takes one trigger; a carrier with a taken slot is never swapped.
	 */
	TYPICALSHOOTER_API FPuzzleSlotPlan Plan(const TArray<FPuzzleSlotCarrier>& Carriers, const TArray<FPuzzleSlotDecorOption>& Options,
		const TArray<FPuzzleSlotNeed>& Needs, FRandomStream& Random);
}
