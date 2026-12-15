// Project-wide level generation settings (Project Settings -> Game -> Level Generation).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LevelGenSettings.generated.h"

class AArenaPuzzle;
class AItemsContainer;
class ALevelMechanism;
class ULevelTileSet;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Level Generation"))
class TYPICALSHOOTER_API ULevelGenSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Distance between the centres of two neighbouring tiles (= the tile's width across its flat sides), cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Geometry", meta = (ClampMin = 100, Units = "cm"))
	float TileSize = 800.f;

	/** One height level, cm. A plain jump must clear it (ledges are passages). */
	UPROPERTY(Config, EditAnywhere, Category = "Geometry", meta = (ClampMin = 10, Units = "cm"))
	float HeightStep = 200.f;

	/** Height of one layer of a layered (rooms) level, cm: floor to floor; a whole number of height steps. */
	UPROPERTY(Config, EditAnywhere, Category = "Geometry", meta = (ClampMin = 100, Units = "cm"))
	float LayerHeight = 600.f;

	/** Seeds tried before generation gives up. */
	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 1))
	int32 MaxAttempts = 8;

	/** Class of the reward containers (arenas, reward rooms, bonus elevators); None = AItemsContainer (BiomeSettings R9). */
	UPROPERTY(Config, EditAnywhere, Category = "Rewards")
	TSoftClassPtr<AItemsContainer> RewardContainerClass = TSoftClassPtr<AItemsContainer>(FSoftObjectPath(TEXT("/Game/Inventory/Bllueprints/BP_ItemsContainer.BP_ItemsContainer_C")));

	/** Loot level of a level built outside a run (in a run the run level decides). */
	UPROPERTY(Config, EditAnywhere, Category = "Rewards", meta = (ClampMin = 1, ClampMax = 100))
	int32 DefaultLootLevel = 1;

	/** Mechanisms of the mechanism doors and bypasses (powered by a soul); None = ALevelMechanism (BiomeSettings R9). */
	UPROPERTY(Config, EditAnywhere, Category = "Actors")
	TSoftClassPtr<ALevelMechanism> MechanismClass;

	/** The arena puzzle with its lamps (ArenaPuzzles R8); None = AArenaPuzzle. */
	UPROPERTY(Config, EditAnywhere, Category = "Actors")
	TSoftClassPtr<AArenaPuzzle> PuzzleClass = TSoftClassPtr<AArenaPuzzle>(FSoftObjectPath(TEXT("/Game/LevelGen/GreyBox/BP_ArenaPuzzle.BP_ArenaPuzzle_C")));

	/** Slab cover length as a share of the hex side: the rest is a way round its ends (LevelStructures R3). */
	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 0.1, ClampMax = 1))
	float CoverLengthShare = 0.5f;

	/** Tiles the tile editors start from: parents of new prefabs, the set a style is previewed with. */
	UPROPERTY(Config, EditAnywhere, Category = "Tiles")
	TSoftObjectPtr<ULevelTileSet> TemplateTileSet = TSoftObjectPtr<ULevelTileSet>(FSoftObjectPath(TEXT("/Game/LevelGen/Tiles/DA_TileSet_GreyRooms.DA_TileSet_GreyRooms")));
};
