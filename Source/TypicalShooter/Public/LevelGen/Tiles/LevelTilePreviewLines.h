// The lines around a shown tile (TileActor R7): its hex cell and neighbours, the piece's face or chamfer, the front arrow,
// the role's envelope and a core's cells. One drawing for the workshop's preview, the set's window and a tile's blueprint.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelTileCell.h"

class ALevelTileActor;
class ULineBatchComponent;

/** Where a tile is shown. */
struct FLevelTilePreviewView
{
	/** Kind of the room the piece stands in. */
	ELevelRoomKind RoomKind = ELevelRoomKind::Corridor;
	/** Height of a chamfer in layers. */
	int32 Layers = 1;
	/** A room core's turn in 60 degree steps. */
	int32 CoreRotation = 0;
};

namespace LevelTilePreviewLines
{
	/** Where the builder puts Tile (null = a floor) on cell (0, 0, 0). */
	TYPICALSHOOTER_API FTransform GetPlacement(const ALevelTileActor* Tile, const FLevelTilePreviewView& View, const FLevelRoomGeometry& Geometry);

	/** The cells of a core or a structure, its anchor on cell (0, 0, 0); none for other tiles. */
	TYPICALSHOOTER_API TArray<FLevelPlacedTileCell> GetCoreCells(const ALevelTileActor* Tile, const FLevelTilePreviewView& View);

	/** Replaces what Lines show. CellFrame: where cell (0, 0, 0) is; bError: the envelope in the colour of an error. */
	TYPICALSHOOTER_API void Draw(const ALevelTileActor* Tile, const FLevelTilePreviewView& View, const FLevelRoomGeometry& Geometry,
		const FTransform& CellFrame, bool bError, ULineBatchComponent& Lines);
}
