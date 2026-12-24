// The prefab of a grey core tile (DA_Core_<Name>), for tests that need a real core.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelCoreTile.h"

namespace CoreTestContent
{
	inline UClass* GetPrefab(const TCHAR* Name)
	{
		const ULevelCoreTile* Tile = LoadObject<ULevelCoreTile>(nullptr, *FString::Printf(TEXT("/Game/Levels/Tiles/Common/Common/Common/DA_Core_%s.DA_Core_%s"), Name, Name));
		return Tile ? Tile->Prefab.LoadSynchronous() : nullptr;
	}
}

#endif
