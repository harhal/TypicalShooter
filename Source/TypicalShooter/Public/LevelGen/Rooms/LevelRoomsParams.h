// Shape of a layered level of rooms, corridors and arenas (LevelRooms R1-R5, R9); grows with the generator steps.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleRoll.h"
#include "LevelRoomsParams.generated.h"

/** How much cover the arenas get and of which kinds (LevelStructures R4). */
/** Steps a reward's rarity rises by for what stands on the easiest way to it (LevelGenerationRules B10). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelRarityStepParams
{
	GENERATED_BODY()

	/** A mechanism door or an elevator's mechanism taking a soul. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rarity", meta = (ClampMin = 0))
	int32 SoulMechanism = 3;

	/** A mechanism door or an elevator's mechanism taking a battery. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rarity", meta = (ClampMin = 0))
	int32 BatteryMechanism = 2;

	/** A reward room's wall to shoot through (no slots for its puzzle). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rarity", meta = (ClampMin = 0))
	int32 DestructibleWall = 1;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelCoverParams
{
	GENERATED_BODY()

	/** Cover pieces per arena cell (rounded per arena); 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float PerCell = 0.6f;

	/** Every arena gets at least this many cover pieces per cell (rounded up), as far as there is room (D7). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float MinPerCell = 0.4f;

	/** At most this many cover pieces touch one cell. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 1))
	int32 MaxPerCell = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float FullWeight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float HalfWeight = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float DestructibleFullWeight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float DestructibleHalfWeight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float PillarWeight = 1.f;

	/** Extra weight of a slab spot sharing an end with a slab already on the arena: chains of slabs (D8). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover|Arrangement", meta = (ClampMin = 0))
	float ChainWeight = 4.f;

	/** Extra weight of a slab spot standing across the line to the arena's middle: cover from the middle (D8). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover|Arrangement", meta = (ClampMin = 0))
	float FacingMiddleWeight = 2.f;

	/** Extra weight of a slab spot next to an entrance (the first cell in from a door) (D8). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover|Arrangement", meta = (ClampMin = 0))
	float EntranceWeight = 2.f;
};

/** Chance of a room kind to get a core, when its tile set has one that fits (LevelGenerationRules B2). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelCoreChances
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores", meta = (ClampMin = 0, ClampMax = 1))
	float BigArena = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores", meta = (ClampMin = 0, ClampMax = 1))
	float SmallArena = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores", meta = (ClampMin = 0, ClampMax = 1))
	float Normal = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores", meta = (ClampMin = 0, ClampMax = 1))
	float Shop = 1.f;

	/** Reward rooms (ELevelRoomKind::Secret). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores", meta = (ClampMin = 0, ClampMax = 1))
	float RewardRoom = 1.f;

	/** The chance of Kind; 0 for corridors and elevator shafts. */
	float Get(ELevelRoomKind Kind) const;

	static FLevelCoreChances All(float Chance);
};

/** Spawn point tiles on the arenas (LevelGenerationRules B4a). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelPointTileParams
{
	GENERATED_BODY()

	/** Spawn tiles per arena cell (rounded per arena). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Tiles", meta = (ClampMin = 0))
	float SpawnPerCell = 0.5f;

	/** Every arena gets at least this many spawn tiles, as far as it has free cells. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Tiles", meta = (ClampMin = 0))
	int32 MinSpawnPerArena = 2;
};

/** Inclusive integer range. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelSizeRange
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 0))
	int32 Min = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 0))
	int32 Max = 1;

	FLevelSizeRange() = default;
	FLevelSizeRange(const int32 InMin, const int32 InMax) : Min(InMin), Max(InMax) {}

	int32 Roll(FRandomStream& Random) const { return Random.RandRange(Min, FMath::Max(Min, Max)); }
	bool Contains(const int32 Value) const { return Value >= Min && Value <= FMath::Max(Min, Max); }
};

/** Independent chances of an arena's bonuses (R10); each is opened by a puzzle (ArenaPuzzles R9). Bonus elevators and reward
    rooms have level counts instead (FLevelRoomsParams::BonusElevatorCount, RewardRoomCount). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelArenaBonusChances
{
	GENERATED_BODY()

	/** One more reward on an arena cell, rarities above the arena's by its puzzle (ArenaPuzzles R10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena", meta = (ClampMin = 0, ClampMax = 1))
	float UpgradedReward = 0.3f;

	FLevelArenaBonusChances() = default;
	explicit FLevelArenaBonusChances(const float InUpgraded) : UpgradedReward(InUpgraded) {}
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelRoomsParams
{
	GENERATED_BODY()

	/** Every layer is a hex of this radius around the origin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 2))
	int32 Radius = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 1, ClampMax = 3))
	int32 LayerCount = 3;

	/** Face of the entrance shaft its door is on (LevelGenerationRules A4): set by the builder to the previous exit door's
	    face, so the player keeps looking the same way; INDEX_NONE = any. */
	UPROPERTY(BlueprintReadOnly, Category = "Shape")
	int32 EntranceFace = INDEX_NONE;

	/** Big arenas on the way to the main exit; the level is split into ArenaCount + 1 zones between them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0))
	int32 ArenaCount = 2;

	/** Optional dead end arenas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0))
	int32 SmallArenaCount = 2;

	/** Corridors and normal rooms grown in every zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape")
	FLevelSizeRange ZoneBlocks = {4, 6};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sizes")
	FLevelSizeRange CorridorLength = {2, 6};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sizes")
	FLevelSizeRange NormalSize = {2, 5};

	/** Always with a radius 1 hex core (7 cells). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sizes")
	FLevelSizeRange BigArenaSize = {7, 12};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sizes")
	FLevelSizeRange SmallArenaSize = {3, 6};

	/** Chance that a block grown from a corridor is a corridor too (otherwise a normal room). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0, ClampMax = 1))
	float CorridorChance = 0.5f;

	/** Chance that a corridor grown from a corridor goes to another layer (stairs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0, ClampMax = 1))
	float StairsChance = 0.3f;

	/** Share of the stairs that are lift shafts instead of ramps (LevelStructures R2a). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0, ClampMax = 1))
	float LiftShare = 0.4f;

	/** Chance that two touching blocks of one zone (corridor / normal room) get one more door: loops inside a zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doors", meta = (ClampMin = 0, ClampMax = 1))
	float LoopChance = 0.3f;

	/** Share of the free route's plain doors that are closed and open by themselves (the rest are open doorways). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doors", meta = (ClampMin = 0, ClampMax = 1))
	float UnlockedShare = 0.5f;

	/** Mechanism doors between touching blocks of different zones: ways around big arenas (fewer if no such blocks). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doors", meta = (ClampMin = 0))
	int32 BypassCount = 1;

	/** Share of touching unlinked block pairs that get a broken (see-through) door, pairs with an arena first. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doors", meta = (ClampMin = 0, ClampMax = 1))
	float BrokenDoorShare = 0.3f;

	/** Reward quality (rarity rank, 0 = the most common) of a big arena. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena", meta = (ClampMin = 0))
	int32 BigArenaQuality = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena", meta = (ClampMin = 0))
	int32 SmallArenaQuality = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FLevelArenaBonusChances BigArenaBonuses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FLevelArenaBonusChances SmallArenaBonuses = FLevelArenaBonusChances(0.4f);

	/** Bonus elevators of the level (LevelGenerationRules A6), at most one per arena; fewer only if no arena has room. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FLevelSizeRange BonusElevatorCount = {1, 2};

	/** Reward rooms (ELevelRoomKind::Secret) of the level (LevelGenerationRules A6): one free cell next to an arena each,
	    arenas taken in turns; fewer only if no arena has room. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FLevelSizeRange RewardRoomCount = {2, 3};

	/** Share of the reward rooms opening from a corridor or a normal room instead of an arena (LevelGenerationRules A6, A7);
	    the other kind of block takes the room when one kind has no room. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena", meta = (ClampMin = 0, ClampMax = 1))
	float SideRewardRoomShare = 0.5f;

	/** Share of normal rooms and big arenas made two layers high where the layer above is free (LevelStructures R11). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vertical", meta = (ClampMin = 0, ClampMax = 1))
	float TallRoomChance = 0.35f;

	/**
	 * Share of big arenas raised to two layers where the layer above is free: a terrace over part of the floor, a ramp up
	 * to it (LevelGenerationRules A5).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vertical", meta = (ClampMin = 0, ClampMax = 1))
	float TwoLayerArenaShare = 0.4f;

	/** Share of the floors between two blocks of adjacent layers made grates (LevelStructures R13). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vertical", meta = (ClampMin = 0, ClampMax = 1))
	float GrateShare = 0.25f;

	/** Zone of the shop (LevelStructures R8); -1 = any, a zone the level does not have = any. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = -1))
	int32 ShopZone = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	FLevelSizeRange ShopSize = {1, 2};

	/** Cover on the arenas (LevelStructures R4). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FLevelCoverParams Cover;

	/** Room cores (LevelGenerationRules B2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores")
	FLevelCoreChances Cores;

	/** Spawn point tiles on the arenas (LevelGenerationRules B4a). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores")
	FLevelPointTileParams PointTiles;

	/** Decor by the walls per cell of a block without a style (corridors, unstyled rooms), from the biome's tile set
	    (LevelGenerationRules B11); styled blocks use their style's MinDecorPerCell-MaxDecorPerCell. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores")
	FLevelSizeRange UnstyledDecorPerCell = {0, 1};

	/** Chance of a CornerDecor tile in a cell corner between two walls without wall decor (LevelGenerationRules B11). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores", meta = (ClampMin = 0, ClampMax = 1))
	float CornerDecorChance = 0.3f;

	/** Rarity steps along the way to a reward (LevelGenerationRules B10); puzzles step by ArenaPuzzles::GetRewardStep. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FLevelRarityStepParams RaritySteps;

	/** The puzzles opening the bonuses; their difficulty sets the bonus rarity (ArenaPuzzles R3, R4, R10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FArenaPuzzleRollParams Puzzles;
};
