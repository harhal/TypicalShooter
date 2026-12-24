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
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
#include "LevelTileTestActors.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestDoor : public ALevelDoor
{
	GENERATED_BODY()
};

/** A door with a mechanism slot, aside of the doorway, and power lamps on each side. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestSlotDoor : public ALevelDoor
{
	GENERATED_BODY()

public:
	ALevelTileTestSlotDoor()
	{
		AddSlot(TEXT("FrontSlot"), 160.0, 0.0);
		AddSlot(TEXT("BackSlot"), -160.0, 180.0);
		AddLamps(TEXT("FrontLamps"), 45.0);
		AddLamps(TEXT("BackLamps"), -45.0);
	}

private:
	void AddLamps(const FName Name, const double X)
	{
		ULevelPowerLampsComponent* Lamps = CreateDefaultSubobject<ULevelPowerLampsComponent>(Name);
		Lamps->SetupAttachment(RootComponent);
		Lamps->SetRelativeLocation(FVector(X, 0.0, 375.0));
		Lamps->bOwnSideOnly = true;
	}

	void AddSlot(const FName Name, const double X, const double Yaw)
	{
		ULevelSlotComponent* Slot = CreateDefaultSubobject<ULevelSlotComponent>(Name);
		Slot->SetupAttachment(RootComponent);
		Slot->SetRelativeLocationAndRotation(FVector(X, 90.0, 15.0), FRotator(0.0, Yaw, 0.0));
		Slot->Kinds = ULevelSlotComponent::MakeKinds({ELevelSlotKind::Mechanism});
	}
};

/** A door without slots. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestBareDoor : public ALevelDoor
{
	GENERATED_BODY()
};

/** A block on the floor with a reward point on its top and power lamps over it. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestRewardPodium : public ALevelTileActor
{
	GENERATED_BODY()

public:
	static constexpr double Height = 30.0;

	ALevelTileTestRewardPodium()
	{
		TileRole = ELevelTileRole::RewardPoint;
		UStaticMeshComponent* Block = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Block"));
		Block->SetupAttachment(RootComponent);
		Block->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Block->SetRelativeTransform(FTransform(FQuat::Identity, FVector(0.0, 0.0, Height / 2.0), FVector(1.6, 1.6, Height / 100.0)));
		Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		ULevelRewardPointComponent* Point = CreateDefaultSubobject<ULevelRewardPointComponent>(TEXT("RewardPoint"));
		Point->ContainerClass = AItemsContainer::StaticClass();
		Point->SetupAttachment(RootComponent);
		Point->SetRelativeLocation(FVector(0.0, 0.0, Height));
		USceneComponent* Lamps = CreateDefaultSubobject<ULevelPowerLampsComponent>(TEXT("PowerLamps"));
		Lamps->SetupAttachment(RootComponent);
		Lamps->SetRelativeLocation(FVector(0.0, 0.0, 220.0));
	}
};

/** A flat plate without collision with a spawn point on it. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestSpawnHatch : public ALevelTileActor
{
	GENERATED_BODY()

public:
	ALevelTileTestSpawnHatch()
	{
		TileRole = ELevelTileRole::SpawnPoint;
		UStaticMeshComponent* Plate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plate"));
		Plate->SetupAttachment(RootComponent);
		Plate->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Plate->SetRelativeTransform(FTransform(FQuat::Identity, FVector(0.0, 0.0, 2.0), FVector(1.8, 1.8, 0.04)));
		Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CreateDefaultSubobject<ULevelSpawnPointComponent>(TEXT("SpawnPoint"))->SetupAttachment(RootComponent);
	}
};

/** A reward point without power lamps and geometry: a tile with errors. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ALevelTileTestBarePodium : public ALevelTileActor
{
	GENERATED_BODY()

public:
	ALevelTileTestBarePodium()
	{
		TileRole = ELevelTileRole::RewardPoint;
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
