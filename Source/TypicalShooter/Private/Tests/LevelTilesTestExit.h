// Test-only exit prefab: an exit class an elevator style's Exit tile can point at (BiomeSettings T5).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelExit.h"
#include "LevelTilesTestExit.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTilesTestExit : public ALevelExit
{
	GENERATED_BODY()
};
