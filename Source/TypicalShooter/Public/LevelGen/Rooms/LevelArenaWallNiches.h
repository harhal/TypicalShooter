// Which arena walls are built as wall niches (PuzzleSlots R6).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

/** A wall piece built as a niche: the arena cell it opens into and the face towards the wall. */
struct TYPICALSHOOTER_API FLevelWallNiche
{
	int32 Piece = INDEX_NONE;
	FLevelCell Cell;
	ELevelCellDir Dir = ELevelCellDir::Right;
	/** The arena's block and kind. */
	int32 Block = INDEX_NONE;
	ELevelRoomKind RoomKind = ELevelRoomKind::BigArena;
};

namespace LevelArenaWallNiches
{
	/**
	 * Horizontal wall pieces with an arena cell on a side (the piece's own cell first), each a niche with ChanceOf(that
	 * arena's block); one roll per piece from Seed and its index, so a piece's roll does not depend on the others.
	 */
	TYPICALSHOOTER_API TArray<FLevelWallNiche> Pick(const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces,
		TFunctionRef<float(int32 Block)> ChanceOf, int32 Seed);
}
