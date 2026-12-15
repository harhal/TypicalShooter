#include "LevelGen/Rooms/LevelRoomStyle.h"

const FLevelMaterialOverride* ULevelRoomStyle::FindMaterialOverride(const ELevelTileRole Role) const
{
	return MaterialOverrides.FindByPredicate([Role](const FLevelMaterialOverride& Override)
	{
		return Override.Role == Role && !Override.Material.IsNull();
	});
}
