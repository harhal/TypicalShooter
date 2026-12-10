// The fixed mini layout a style preview builds (LevelTiles R8): a room, a corridor with stairs to the second layer, a
// tall room with a railing over it, an arena with doorways and a grated cell — every tile role but the niche.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

namespace LevelStylePreviewLayout
{
	/** Cell (0, 0) of layer 0 belongs to the room. */
	TYPICALSHOOTER_API FLevelRoomLayout Make();
}
