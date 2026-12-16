// Test-only actors of the tile roles whose prefab does something (BiomeSettings R13).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelLift.h"
#include "LevelTileTestActors.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestDoor : public ALevelDoor
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestLift : public ALevelLift
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestCab : public ALevelElevatorCab
{
	GENERATED_BODY()
};
