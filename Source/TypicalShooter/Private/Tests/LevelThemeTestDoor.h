// Test-only door: a door class a level theme can name (BiomeSettings R4).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelThemeTestDoor.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class ALevelThemeTestDoor : public ALevelDoor
{
	GENERATED_BODY()
};
