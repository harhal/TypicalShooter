// How a tile preview shows a room core (CoreEditor R4): turned as the builder turns it, its cells filled with their roles'
// colours on the floor.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelTileCell.h"

class ULineBatchComponent;

namespace LevelTilePreviewCore
{
	/** The core's transform with its anchor on cell (0, 0, 0), turned by Rotation steps (ALevelRoomsBuilder::GetCoreTransform). */
	TYPICALSHOOTER_API FTransform GetTransform(const FLevelRoomGeometry& Geometry, int32 Rotation);

	/** One fill (centre first) and an outline per cell in the role's colour, a little over the floor, in Origin's frame. */
	TYPICALSHOOTER_API void DrawCells(const FLevelRoomGeometry& Geometry, const TArray<FLevelPlacedTileCell>& Cells, const FTransform& Origin,
		ULineBatchComponent& Lines);
}
