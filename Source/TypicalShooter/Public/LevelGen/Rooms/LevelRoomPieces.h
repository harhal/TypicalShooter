// The static geometry of a layered level as a list of pieces: floors, stair ramps, walls, doorways (LevelRooms R1, R13, R20).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"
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
	/** A corridor floor stripe from the cell's centre to the face Dir: towards the next corridor cell, or to a door
	 *  (Door set) — corridors read as one structure, their doors are marked (R22). */
	Stripe,
	/** A wall inside a corridor cell cutting off an unused hex corner (Chamfer, Layers high): corridors read as elongated
	 *  tubes, stairs as strips along their ramp (LevelStructures R1, R2). Its middle is a wall decor slot (R1a). */
	Chamfer,
	/** A low railing with a gap on an overlook face (LevelStructures R12), listed from the upper cell. */
	Railing,
	/** A grated floor in place of Floor (LevelStructures R13): walkable, sight and shots pass. */
	Grate,
};

struct TYPICALSHOOTER_API FLevelRoomPiece
{
	ELevelRoomPieceKind Kind = ELevelRoomPieceKind::Floor;
	FLevelCell Cell;
	/** Walls / doorways: the face (listed once, from one side); ramps: the uphill face; stripes: the face they run to. */
	ELevelCellDir Dir = ELevelCellDir::Right;
	/** Kind of the block the piece belongs to (themed floors). */
	ELevelRoomKind RoomKind = ELevelRoomKind::Normal;
	/** Doorways, door stripes: index of the door in the layout. */
	int32 Door = INDEX_NONE;
	/** Chamfers: the wall in the cell's plane (hex circumradius 1, see LevelCorridorOutline). */
	FLevelChamfer Chamfer;
	/** Chamfers: height in layers (2 in the lower cell of stairs, covering the upper one too). */
	int32 Layers = 1;
};

namespace LevelRoomPieces
{
	/**
	 * Every piece of Layout: a floor per cell (none over a ramp: the upper stair cell is open; an elevator shaft only at its
	 * bottom), a ramp per lower stair
	 * cell, and one wall or doorway per face between different blocks or a block and the outside (faces inside a block
	 * stay open). Doorways are listed from their door's cell. Corridor cells but stair cells get a stripe to every face
	 * open to their corridor and to every door on a face.
	 * Corridor cells get chamfers cutting the corners outside their open faces; the lower stair cell gets two layer high
	 * chamfers along its ramp, the upper one none.
	 * Tall rooms (LevelStructures R11, R12): no floor in their air; a block's face to the air is a railing where it is an
	 * overlook (a corridor's chamfers leave it open), else a wall; the air's faces to nothing and to another room's air
	 * are walls on the air's layer, so the room's walls are two layers high.
	 */
	TYPICALSHOOTER_API TArray<FLevelRoomPiece> Collect(const FLevelRoomLayout& Layout);

	/** Faces of Cell open to its own block or carrying a door: bit F = face F. */
	TYPICALSHOOTER_API int32 GetOpenFaces(const FLevelRoomLayout& Layout, const FLevelCell& Cell);
}
