// The items of the design's example as they are in the game (ItemUpgrades, "Пример"): hand-edited assets.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/ItemDefinition.h"

namespace ItemExampleContent
{
	/** Name = "Gauss" for DA_Item_Gauss; null if there is no such asset. */
	inline const UItemDefinition* Load(const TCHAR* Name)
	{
		return LoadObject<UItemDefinition>(nullptr,
			*FString::Printf(TEXT("/Game/Items/Definitions/Common/Common/Common/DA_Item_%s.DA_Item_%s"), Name, Name));
	}
}

#endif
