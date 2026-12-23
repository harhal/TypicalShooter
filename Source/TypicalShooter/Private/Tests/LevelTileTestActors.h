// Test-only actors of the tile roles whose prefab does something (BiomeSettings R13).

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "ItemsContainer.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "Shop/LevelShopOffer.h"
#include "LevelTileTestActors.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestDoor : public ALevelDoor
{
	GENERATED_BODY()
};

/** A door whose slots (a bypass mechanism) are moved aside. */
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

/** A block on the floor with a reward point on its top and power lamps over it. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestRewardPodium : public ALevelTilePrefabActor
{
	GENERATED_BODY()

public:
	static constexpr double Height = 30.0;

	ALevelTileTestRewardPodium()
	{
		UStaticMeshComponent* Block = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Block"));
		Block->SetupAttachment(RootComponent);
		Block->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Block->SetRelativeTransform(FTransform(FQuat::Identity, FVector(0.0, 0.0, Height / 2.0), FVector(1.6, 1.6, Height / 100.0)));
		Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		USceneComponent* Point = CreateDefaultSubobject<ULevelRewardPointComponent>(TEXT("RewardPoint"));
		Point->SetupAttachment(RootComponent);
		Point->SetRelativeLocation(FVector(0.0, 0.0, Height));
		USceneComponent* Lamps = CreateDefaultSubobject<ULevelPowerLampsComponent>(TEXT("PowerLamps"));
		Lamps->SetupAttachment(RootComponent);
		Lamps->SetRelativeLocation(FVector(0.0, 0.0, 220.0));
	}
};

/** A flat plate without collision with a spawn point on it. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestSpawnHatch : public ALevelTilePrefabActor
{
	GENERATED_BODY()

public:
	ALevelTileTestSpawnHatch()
	{
		UStaticMeshComponent* Plate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plate"));
		Plate->SetupAttachment(RootComponent);
		Plate->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Plate->SetRelativeTransform(FTransform(FQuat::Identity, FVector(0.0, 0.0, 2.0), FVector(1.8, 1.8, 0.04)));
		Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CreateDefaultSubobject<ULevelSpawnPointComponent>(TEXT("SpawnPoint"))->SetupAttachment(RootComponent);
	}
};

/** A reward point without power lamps. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestBarePodium : public ALevelTilePrefabActor
{
	GENERATED_BODY()

public:
	ALevelTileTestBarePodium()
	{
		CreateDefaultSubobject<ULevelRewardPointComponent>(TEXT("RewardPoint"))->SetupAttachment(RootComponent);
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

public:
	ALevelTileTestButton() { GetStates()->Effort = 7; }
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
class ALevelTileTestPodium : public ALevelTileTestRewardPodium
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
		GetStates()->Effort = 2;
	}
};
