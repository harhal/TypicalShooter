#include "LevelGen/LevelBiome.h"

#include "LevelGen/Tiles/LevelTileStyle.h"

const FLevelVisualTheme& ULevelBiome::GetTheme() const
{
	return Style ? Style->Theme : Theme;
}
