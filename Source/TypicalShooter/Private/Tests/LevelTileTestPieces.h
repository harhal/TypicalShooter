// Test-only tiles (TileActor R4): plain pieces that differ only by their class, cores and a structure with their cells.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "LevelTileTestActors.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "Tests/LevelTileTestCells.h"
#include "LevelTileTestPieces.generated.h"

/** A static piece with an empty mesh component: a test that needs materials gives it a mesh. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestPiece : public ALevelTileActor
{
	GENERATED_BODY()

public:
	ALevelTileTestPiece()
	{
		Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
		Mesh->SetupAttachment(RootComponent);
	}

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Mesh;
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestPieceB : public ALevelTileTestPiece
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestPieceC : public ALevelTileTestPiece
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestPieceD : public ALevelTileTestPiece
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestPieceE : public ALevelTileTestPiece
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestPieceF : public ALevelTileTestPiece
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestPieceG : public ALevelTileTestPiece
{
	GENERATED_BODY()
};

/** One Solid cell without points; stands at doors too. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestDoorCore : public ALevelCoreTileActor
{
	GENERATED_BODY()

public:
	ALevelTileTestDoorCore() { bAllowsDoorCells = true; }
};

/** Two Solid cells in the middle of a floor: the shape of an arena. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestHallCore : public ALevelCoreTileActor
{
	GENERATED_BODY()

public:
	ALevelTileTestHallCore()
	{
		Cells = LevelTileTestCells::WithFloorAround({{FHhAxialCoord(0, 0), ELevelTileCellRole::Solid}, {FHhAxialCoord(1, 0), ELevelTileCellRole::Solid}});
	}
};

/** Anchor Solid, its right and top right neighbours Free. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ALevelTileTestFreeCellsCore : public ALevelCoreTileActor
{
	GENERATED_BODY()

public:
	ALevelTileTestFreeCellsCore()
	{
		Cells = {{FHhAxialCoord(0, 0), ELevelTileCellRole::Solid}, {FHhAxialCoord(1, 0), ELevelTileCellRole::Free},
			{FHhAxialCoord(1, -1), ELevelTileCellRole::Free}};
	}
};

/** Anchor Solid, its right and top right neighbours SpawnPoint, floor around: the shape of an arena. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestSpawnCellsCore : public ALevelCoreTileActor
{
	GENERATED_BODY()

public:
	ALevelTileTestSpawnCellsCore()
	{
		Cells = LevelTileTestCells::WithFloorAround({{FHhAxialCoord(0, 0), ELevelTileCellRole::Solid},
			{FHhAxialCoord(1, 0), ELevelTileCellRole::SpawnPoint}, {FHhAxialCoord(1, -1), ELevelTileCellRole::SpawnPoint}});
	}
};

/** A spawn point on its Solid anchor, floor around: the shape of an arena. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestSpawnCore : public ALevelCoreTileActor
{
	GENERATED_BODY()

public:
	ALevelTileTestSpawnCore()
	{
		Cells = LevelTileTestCells::WithFloorAround({{FHhAxialCoord(0, 0), ELevelTileCellRole::Solid}});
		CreateDefaultSubobject<ULevelSpawnPointComponent>(TEXT("SpawnPoint"))->SetupAttachment(RootComponent);
	}
};

/** One cell, a reward point as high as the podium's; stands at doors too. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestRewardCore : public ALevelCoreTileActor
{
	GENERATED_BODY()

public:
	ALevelTileTestRewardCore()
	{
		bAllowsDoorCells = true;
		ULevelRewardPointComponent* Point = CreateDefaultSubobject<ULevelRewardPointComponent>(TEXT("RewardPoint"));
		Point->ContainerClass = AItemsContainer::StaticClass();
		Point->SetupAttachment(RootComponent);
		Point->SetRelativeLocation(FVector(0.0, 0.0, ALevelTileTestRewardPodium::Height));
	}
};

/** A one cell shop tile, stands at doors too; its offers stand in a row, facing its +Y. */
UCLASS(Abstract, NotBlueprintable, HideDropdown)
class ALevelTileTestShopBase : public ALevelCoreTileActor
{
	GENERATED_BODY()

public:
	ALevelTileTestShopBase()
	{
		TileRole = ELevelTileRole::Shop;
		bAllowsDoorCells = true;
	}

	static FTransform GetSlot(const int32 Index) { return FTransform(FRotator(0.0, 90.0, 0.0), FVector(110.0 * Index - 165.0, 0.0, 50.0)); }

protected:
	void AddSlots(const int32 Count)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			ULevelSlotComponent* Slot = CreateDefaultSubobject<ULevelSlotComponent>(*FString::Printf(TEXT("Offer%d"), Index));
			Slot->Kinds = ULevelSlotComponent::MakeKinds({ELevelSlotKind::ShopOffer});
			Slot->SetupAttachment(RootComponent);
			Slot->SetRelativeTransform(GetSlot(Index));
		}
	}
};

/** Room for an item, two batteries and a soul. */
UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestShop : public ALevelTileTestShopBase
{
	GENERATED_BODY()

public:
	ALevelTileTestShop() { AddSlots(4); }
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestSmallShop : public ALevelTileTestShopBase
{
	GENERATED_BODY()

public:
	ALevelTileTestSmallShop() { AddSlots(2); }
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestEmitter : public AActor
{
	GENERATED_BODY()

public:
	ALevelTileTestEmitter() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
};

UCLASS(NotBlueprintable, HideDropdown)
class ALevelTileTestCatcher : public AActor
{
	GENERATED_BODY()

public:
	ALevelTileTestCatcher() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
};

/** An emitter, a Free cell for its beam and a catcher facing back. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ALevelTileTestLaser : public ALevelStructureTileActor
{
	GENERATED_BODY()

public:
	ALevelTileTestLaser()
	{
		Cells = {{FHhAxialCoord(0, 0), ELevelTileCellRole::Solid}, {FHhAxialCoord(1, 0), ELevelTileCellRole::Free},
			{FHhAxialCoord(2, 0), ELevelTileCellRole::Solid}};
		FLevelStructurePart Emitter;
		Emitter.Prefab = ALevelTileTestEmitter::StaticClass();
		FLevelStructurePart Catcher;
		Catcher.Prefab = ALevelTileTestCatcher::StaticClass();
		Catcher.Offset = FHhAxialCoord(2, 0);
		Catcher.Facing = 3;
		Parts = {Emitter, Catcher};
	}
};
