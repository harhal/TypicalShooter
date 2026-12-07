// The static geometry of a layered level as a list of pieces: floors, stair ramps, walls, doorways (LevelRooms R1, R13, R20).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

enum class ELevelRoomPieceKind : uint8
{
	/** A cell's floor (also the ceiling of the cell below). */
	Floor,
	/** The lower cell of stairs: a ramp across the cell up to the next layer, rising towards Dir. */
	Ramp,
	/** A solid face between two blocks, or between a block and the outside. */
	Wall,
	/** A face with a door (any state): a wall with an opening the door fills. */
	Doorway,
};

struct TYPICALSHOOTER_API FLevelRoomPiece
{
	ELevelRoomPieceKind Kind = ELevelRoomPieceKind::Floor;
	FLevelCell Cell;
	/** Walls / doorways: the face (listed once, from one side); ramps: the uphill face. */
	ELevelCellDir Dir = ELevelCellDir::Right;
	/** Kind of the block the piece belongs to (themed floors). */
	ELevelRoomKind RoomKind = ELevelRoomKind::Normal;
	/** Doorways: index of the door in the layout. */
	int32 Door = INDEX_NONE;
};

namespace LevelRoomPieces
{
	/**
	 * Every piece of Layout: a floor per cell (none over a ramp: the upper stair cell is open), a ramp per lower stair
	 * cell, and one wall or doorway per face between different blocks or a block and the outside (faces inside a block
	 * stay open). Doorways are listed from their door's cell.
	 */
	TYPICALSHOOTER_API TArray<FLevelRoomPiece> Collect(const FLevelRoomLayout& Layout);
}
