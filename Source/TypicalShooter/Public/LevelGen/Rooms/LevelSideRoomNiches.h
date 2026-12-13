// Wall niches of the corridor / normal room a reward room opens from: where its puzzle's triggers stand
// (LevelGenerationRules A7, PuzzleSlots).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelArenaWallNiches.h"

namespace LevelSideRoomNiches
{
	/**
	 * For every puzzle of a corridor / normal room whose triggers go into slots (not mechanisms): Spec.TriggerCount
	 * horizontal walls of that block become niches, the nearest to its reward room's door first (ties: piece order).
	 * Walls already in Taken are skipped; fewer niches if the block has fewer walls. Pure: the same everywhere.
	 */
	TYPICALSHOOTER_API TArray<FLevelWallNiche> Pick(const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces,
		const TArray<FLevelWallNiche>& Taken);
}
