#include "LevelGen/Rooms/LevelArenaStyle.h"

#include "LevelGen/Tiles/LevelTileStyle.h"

const FLevelVisualTheme& ULevelArenaStyle::GetTheme() const
{
	return TileStyle ? TileStyle->Theme : Theme;
}
