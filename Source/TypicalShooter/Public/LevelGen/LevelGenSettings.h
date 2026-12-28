// Project-wide level generation settings (Project Settings -> Game -> Level Generation).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LevelGenSettings.generated.h"

class ALevelKeyCard;
class ULevelTileSet;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Level Generation"))
class TYPICALSHOOTER_API ULevelGenSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const ULevelGenSettings& Get() { return *GetDefault<ULevelGenSettings>(); }

	/** Distance between the centres of two neighbouring tiles (= the tile's width across its flat sides), cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Geometry", meta = (ClampMin = 100, Units = "cm"))
	float TileSize = 0.f;

	/** Height of one layer of a layered (rooms) level, cm: floor to floor. */
	UPROPERTY(Config, EditAnywhere, Category = "Geometry", meta = (ClampMin = 100, Units = "cm"))
	float LayerHeight = 0.f;

	/** Seeds tried before generation gives up. */
	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 1))
	int32 MaxAttempts = 0;

	/** Loot level of a level built outside a run (in a run the run level decides). */
	UPROPERTY(Config, EditAnywhere, Category = "Rewards", meta = (ClampMin = 1, ClampMax = 100))
	int32 DefaultLootLevel = 1;

	/** Tiles the tile editors start from: parents of new prefabs, the set a style is previewed with. */
	UPROPERTY(Config, EditAnywhere, Category = "Tiles")
	TSoftObjectPtr<ULevelTileSet> TemplateTileSet;

	/** Actor tag of the pieces a level is built of. */
	UPROPERTY(Config, EditAnywhere, Category = "Tiles")
	FName PieceTag;

	/** How far a prefab may stick out of its cell or face, in tile widths. */
	UPROPERTY(Config, EditAnywhere, Category = "Tile checks", meta = (ClampMin = 0))
	float SpareShare = 0.f;

	/** The space a wall may take across its face, in tile widths. */
	UPROPERTY(Config, EditAnywhere, Category = "Tile checks", meta = (ClampMin = 0))
	float WallThicknessShare = 0.f;

	/** The space of a pillar and of a slot's object, in tile widths. */
	UPROPERTY(Config, EditAnywhere, Category = "Tile checks", meta = (ClampMin = 0))
	float PillarWidthShare = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Tile checks", meta = (ClampMin = 0))
	float SlotSpaceShare = 0.f;

	/** Chamfer ends may overlap their neighbours by about a wall thickness. */
	UPROPERTY(Config, EditAnywhere, Category = "Tile checks", meta = (ClampMin = 0, Units = "cm"))
	float ChamferEndSpare = 0.f;

	/** How far a floor's top may be off the origin. */
	UPROPERTY(Config, EditAnywhere, Category = "Tile checks", meta = (ClampMin = 0, Units = "cm"))
	float FloorTopTolerance = 0.f;

	/** How often arenas, bonus elevators and exits look for players. */
	UPROPERTY(Config, EditAnywhere, Category = "Rooms", meta = (ClampMin = 0, Units = "s"))
	float PlayerCheckInterval = 0.f;

	/** Share of an exit cab's ride after which the next level is built (the rest of the ride goes on in it). */
	UPROPERTY(Config, EditAnywhere, Category = "Rooms", meta = (ClampMin = 0, ClampMax = 1))
	float RebuildRideShare = 0.f;

	/** How far an exit stands inside its elevator from the wall it covers. */
	UPROPERTY(Config, EditAnywhere, Category = "Rooms", meta = (ClampMin = 0, Units = "cm"))
	float ExitInset = 0.f;

	/** Enemies spread this far around a spawn point, in tile widths. */
	UPROPERTY(Config, EditAnywhere, Category = "Rooms", meta = (ClampMin = 0))
	float SpawnSpread = 0.f;

	/** Seconds from an arena's start of a fight to its first wave / from a wave beaten to the next. */
	UPROPERTY(Config, EditAnywhere, Category = "Rooms", meta = (ClampMin = 0, Units = "s"))
	float FirstWaveDelay = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Rooms", meta = (ClampMin = 0, Units = "s"))
	float WaveDelay = 0.f;

	/** Tries per wanted block before a zone gives up growing (it keeps what it has). */
	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 1))
	int32 ZoneTriesPerBlock = 1;

	/** Extra blocks a zone may grow when what comes after it (arena / exit) does not fit. */
	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 0))
	int32 ZoneExtraGrowth = 0;

	/** Floor cells a two layer arena keeps free of its terrace. */
	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 1))
	int32 MinCellsBesideTerrace = 1;

	/** Cosine of the angle within which a cover still faces the middle of its arena. */
	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 0, ClampMax = 1))
	double CoverFacingCos = 0.0;

	/** A cover closer than this to the middle faces nowhere, in hex sides. */
	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 0))
	double CoverMiddleTolerance = 0.0;

	/** An encounter's enemy costs at least this: a free one would fill every wave. */
	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 0))
	float MinEnemyCost = 0.f;

	/** Seeds a layout profile is tried on by its validation. */
	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 1))
	int32 ProfileCheckSeeds = 1;

	/** Seed numbers kept for each role of actor tiles and each kind of slot objects: more than a level has of them. Another value rerolls every level. */
	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 1))
	int32 ActorTileSeedRange = 1;

	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 1))
	int32 SlotObjectSeedRange = 1;

	/** Name of the container with a reward / with the boss's reward. */
	UPROPERTY(Config, EditAnywhere, Category = "Rewards")
	FText RewardName;

	UPROPERTY(Config, EditAnywhere, Category = "Rewards")
	FText BossRewardName;

	/** The key to the exits a beaten boss leaves (BossArena R7). */
	UPROPERTY(Config, EditAnywhere, Category = "Rewards")
	TSoftClassPtr<ALevelKeyCard> KeyCardClass;

	/** Where it stands beside the boss's reward, in the frame of its point (+X the way it faces). */
	UPROPERTY(Config, EditAnywhere, Category = "Rewards", meta = (Units = "cm"))
	FVector KeyCardOffset = FVector::ZeroVector;
};
