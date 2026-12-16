// Test-only actors of the tile roles whose prefab does something (BiomeSettings R13).

#pragma once

#include "CoreMinimal.h"
#include "ItemsContainer.h"
#include "LevelGen/GreyBox/LevelGreyRewardPodium.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "Shop/LevelShopOffer.h"
#include "LevelTileTestActors.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestDoor : public ALevelDoor
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestCab : public ALevelElevatorCab
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestButton : public AArenaButtonTrigger
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestLamps : public AArenaPuzzle
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestOffer : public ALevelShopOffer
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestContainer : public AItemsContainer
{
	GENERATED_BODY()
};

/** A reward podium giving out the test container. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestPodium : public ALevelGreyRewardPodium
{
	GENERATED_BODY()

public:
	ALevelTileTestPodium()
	{
		FindComponentByClass<ULevelRewardPointComponent>()->ContainerClass = ALevelTileTestContainer::StaticClass();
	}
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestMechanism : public ALevelMechanism
{
	GENERATED_BODY()

public:
	ALevelTileTestMechanism(const FObjectInitializer& ObjectInitializer)
		: Super(ObjectInitializer)
	{
		Resource = EPowerSourceRefill::Battery;
	}
};
