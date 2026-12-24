// A grey core tile (BP_GreyRoom_Core_<Name>), for tests that need a real core.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"

namespace CoreTestContent
{
	inline UClass* GetPrefab(const TCHAR* Name)
	{
		return LoadClass<ALevelCoreTileActor>(nullptr, *FString::Printf(TEXT("/Game/Levels/Prefabs/Common/Common/Common/BP_GreyRoom_Core_%s.BP_GreyRoom_Core_%s_C"), Name, Name));
	}
}

#endif
