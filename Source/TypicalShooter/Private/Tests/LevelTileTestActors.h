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
#include "LevelGen/Tiles/LevelSlotComponent.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "Shop/LevelShopOffer.h"
#include "LevelTileTestActors.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestDoor : public ALevelDoor
{
	GENERATED_BODY()
};

/** A door whose slots (a puzzle's lamps, a bypass mechanism) are moved aside. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestSlotDoor : public ALevelDoor
{
	GENERATED_BODY()

public:
	ALevelTileTestSlotDoor()
	{
		TInlineComponentArray<ULevelSlotComponent*> Slots(this);
		for (ULevelSlotComponent* Slot : Slots)
		{
			Slot->SetRelativeLocation(Slot->GetRelativeLocation() + FVector(0.0, 90.0, 15.0));
		}
	}
};

/** A door without slots. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestBareDoor : public ALevelDoor
{
	GENERATED_BODY()

public:
	ALevelTileTestBareDoor()
	{
		TInlineComponentArray<ULevelSlotComponent*> Slots(this);
		for (ULevelSlotComponent* Slot : Slots)
		{
			Slot->Kinds = 0;
		}
	}
};

/** A reward podium with its lamp slot moved aside. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestSlotPodium : public ALevelGreyRewardPodium
{
	GENERATED_BODY()

public:
	ALevelTileTestSlotPodium()
	{
		if (ULevelSlotComponent* Slot = FindComponentByClass<ULevelSlotComponent>())
		{
			Slot->SetRelativeLocation(FVector(60.0, 0.0, 310.0));
		}
	}
};

/** A reward podium without a lamp slot. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestBarePodium : public ALevelGreyRewardPodium
{
	GENERATED_BODY()

public:
	ALevelTileTestBarePodium()
	{
		if (ULevelSlotComponent* Slot = FindComponentByClass<ULevelSlotComponent>())
		{
			Slot->Kinds = 0;
		}
	}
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
