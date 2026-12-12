// Test-only pillar prefab: a cover class a tile set's pillar tile can point at (PuzzleSlots R4).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelTilesTestPillar.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTilesTestPillar : public ALevelCover
{
	GENERATED_BODY()
};
