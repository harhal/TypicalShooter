// Shape of a layered level of rooms, corridors and arenas (LevelRooms R1-R5, R9); grows with the generator steps.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelArenaOptions.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleRoll.h"
#include "LevelRoomsParams.generated.h"

/** How much of a working level is put behind sources of power, step by step (TileStates R27-R29, R35). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelPowerParams
{
	GENERATED_BODY()

	/** Share of the main route's plain doors held open by a mechanism with its element inside, behind the door (R30a), but in the last zone (BossArena R3). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power", meta = (ClampMin = 0, ClampMax = 1))
	float MainRouteShare = 0.f;

	/** Share of the branches (bypasses, reward rooms, upgraded rewards) that get a source. Without one a
	    bypass is open, a reward room is behind a wall to shoot through, the others come once the arena is cleared. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power", meta = (ClampMin = 0, ClampMax = 1))
	float BranchShare = 0.f;

	/** Share of the powered bypasses whose source is a mechanism; a puzzle for the rest. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power", meta = (ClampMin = 0, ClampMax = 1))
	float BypassMechanismShare = 0.f;

	/** The same for reward rooms (upgraded rewards always take a puzzle). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power", meta = (ClampMin = 0, ClampMax = 1))
	float RewardMechanismShare = 0.f;

	/** Share of the branches' mechanisms left without their element: the player brings one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power", meta = (ClampMin = 0, ClampMax = 1))
	float EmptyShare = 0.f;

	/** Share of the branches' mechanisms that a puzzle has to power before their element goes in or out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power", meta = (ClampMin = 0, ClampMax = 1))
	float UnpoweredShare = 0.f;
};

/** Big arenas over two layers: the floor and a terrace over part of it (LevelGenerationRules A5). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelTwoLayerParams
{
	GENERATED_BODY()

	/** The terrace takes this share of the floor's cells (at least one cell, the floor keeps at least two). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Two Layers", meta = (ClampMin = 0, ClampMax = 1))
	float TerraceShare = 0.f;

	/** Arenas with fewer floor cells get no terrace. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Two Layers", meta = (ClampMin = 3))
	int32 MinFloorCells = 0;
};

/** How much cover the arenas get and of which kinds (LevelStructures R4). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelCoverParams
{
	GENERATED_BODY()

	/** Share of an arena's cells cover takes (rounded per arena; a slab takes two, a pillar or a corner one, TileOccupancy R3); 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0, ClampMax = 1))
	float PerCell = 0.f;

	/** Cover takes at least this share of every arena's cells (rounded up), as far as there is room (D7). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0, ClampMax = 1))
	float MinPerCell = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float FullWeight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float HalfWeight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float DestructibleFullWeight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float DestructibleHalfWeight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float PillarWeight = 1.f;

	/** Corner cover: two walls in one cell covering two ways (TileOccupancy R7). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover", meta = (ClampMin = 0))
	float CornerWeight = 1.f;

	/** Extra weight of a slab spot sharing an end with a slab already on the arena: chains of slabs (D8). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover|Arrangement", meta = (ClampMin = 0))
	float ChainWeight = 0.f;

	/** Extra weight of a slab spot standing across the line to the arena's middle: cover from the middle (D8). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover|Arrangement", meta = (ClampMin = 0))
	float FacingMiddleWeight = 0.f;

	/** Extra weight of a slab spot next to an entrance (the first cell in from a door) (D8). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover|Arrangement", meta = (ClampMin = 0))
	float EntranceWeight = 0.f;
};

/** Chance of a room kind to get a core, when its tile set has one that fits (LevelGenerationRules B2). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelCoreChances
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores", meta = (ClampMin = 0, ClampMax = 1))
	float BigArena = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores", meta = (ClampMin = 0, ClampMax = 1))
	float SmallArena = 0.f;

	/** Reward rooms (ELevelRoomKind::RewardRoom). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores", meta = (ClampMin = 0, ClampMax = 1))
	float RewardRoom = 1.f;

	/** The chance of Kind; 0 for corridors and elevator shafts, always 1 for the shop: its tile sells (TileActor R13). */
	float Get(ELevelRoomKind Kind) const;

	static FLevelCoreChances All(float Chance);
};

/** How often arenas and corridors get multi-tile structures (CoreEditor R5): each of up to Max tries succeeds with the chance. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelStructureChances
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Structures", meta = (ClampMin = 0, ClampMax = 1))
	float Arena = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Structures", meta = (ClampMin = 0))
	int32 MaxPerArena = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Structures", meta = (ClampMin = 0, ClampMax = 1))
	float Corridor = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Structures", meta = (ClampMin = 0))
	int32 MaxPerCorridor = 1;

	/** The chance of each try in a block of Kind; 0 for other kinds. */
	float GetChance(ELevelRoomKind Kind) const;
	/** Tries in a block of Kind; 0 for other kinds. */
	int32 GetMax(ELevelRoomKind Kind) const;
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
	float UpgradedReward = 0.f;

	FLevelArenaBonusChances() = default;
	explicit FLevelArenaBonusChances(const float InUpgraded) : UpgradedReward(InUpgraded) {}
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelRoomsParams
{
	GENERATED_BODY()

	/** Every layer is a hex of this radius around the origin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 2))
	int32 Radius = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 1, ClampMax = 3))
	int32 LayerCount = 1;

	/** How far past that edge a part may stand when it finds no room inside (ArenaCores R15), cells. The entrance and the boss
	    arena never do. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0))
	int32 Overflow = 0;

	/** Face of the entrance shaft its door is on (LevelGenerationRules A4): set by the builder to the previous exit door's
	    face, so the player keeps looking the same way; INDEX_NONE = any. */
	UPROPERTY(BlueprintReadOnly, Category = "Shape")
	int32 EntranceFace = INDEX_NONE;

	/** Big arenas on the way to the boss arena; the level is split into ArenaCount + 1 zones between them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0))
	int32 ArenaCount = 0;

	/** Optional dead end arenas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0))
	int32 SmallArenaCount = 0;

	/** Corridors and normal rooms grown in every zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape")
	FLevelSizeRange ZoneBlocks;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sizes")
	FLevelSizeRange CorridorLength;

	/** Always with a radius 1 hex core (7 cells). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sizes")
	FLevelSizeRange BigArenaSize;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sizes")
	FLevelSizeRange SmallArenaSize;

	/** Chance that a corridor grown from a corridor goes to another layer (stairs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0, ClampMax = 1))
	float StairsChance = 0.f;

	/** Chance that two touching blocks of one zone (corridor / normal room) get one more door: loops inside a zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doors", meta = (ClampMin = 0, ClampMax = 1))
	float LoopChance = 0.f;

	/** Share of the free route's plain doors that are closed and open by themselves (the rest are open doorways). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doors", meta = (ClampMin = 0, ClampMax = 1))
	float UnlockedShare = 0.f;

	/** Mechanism doors between touching blocks of different zones: ways around big arenas (fewer if no such blocks). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doors", meta = (ClampMin = 0))
	int32 BypassCount = 1;

	/** Share of touching unlinked block pairs that get a broken (see-through) door, pairs with an arena first. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doors", meta = (ClampMin = 0, ClampMax = 1))
	float BrokenDoorShare = 0.f;

	/** Reward quality (rarity rank, 0 = the most common) of a big arena. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena", meta = (ClampMin = 0))
	int32 BigArenaQuality = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena", meta = (ClampMin = 0))
	int32 SmallArenaQuality = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FLevelArenaBonusChances BigArenaBonuses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FLevelArenaBonusChances SmallArenaBonuses;

	/** Bonus elevators of the level (LevelGenerationRules A6), at most one per arena; fewer only if no arena has room. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FLevelSizeRange BonusElevatorCount;

	/** Reward rooms (ELevelRoomKind::RewardRoom) of the level (LevelGenerationRules A6): one free cell next to an arena each,
	    arenas taken in turns; fewer only if no arena has room. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FLevelSizeRange RewardRoomCount;

	/** Share of the reward rooms opening from a corridor or a normal room instead of an arena (LevelGenerationRules A6, A7);
	    the other kind of block takes the room when one kind has no room. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena", meta = (ClampMin = 0, ClampMax = 1))
	float SideRewardRoomShare = 0.f;

	/**
	 * The biome's big arena styles, one per entry of FLevelBiomeRooms::BigArenaStyles (BiomeSettings R10a): the builder fills
	 * them from the biome before generating. Empty: every big arena one layer.
	 */
	UPROPERTY()
	TArray<FLevelArenaStyleOption> BigArenaStyles;

	/** The cores of the boss arena's style: its shape is one of them (ArenaCores R1). Not sent to clients: they read the same
	 *  assets (LevelRoomStyles::GetPlanParams). */
	UPROPERTY(NotReplicated)
	TArray<FLevelArenaCoreOption> BossArenaCores;

	/** The boss arena style's size and height (BossArena R6), filled by the builder like BigArenaStyles. */
	UPROPERTY()
	FLevelSizeRange BossArenaSize = {0, 0};

	UPROPERTY()
	ELevelRoomHeight BossArenaHeight = ELevelRoomHeight::OneLayer;

	/** The biome's corridor style's StraightChance (BiomeSettings R14), filled by the builder like BigArenaStyles. */
	UPROPERTY()
	float CorridorStraightChance = 0.f;

	/** Big arenas whose style is two layers high (LevelGenerationRules A5). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vertical")
	FLevelTwoLayerParams TwoLayer;

	/** Share of the floors between two blocks of adjacent layers made grates (LevelStructures R13). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vertical", meta = (ClampMin = 0, ClampMax = 1))
	float GrateShare = 0.f;

	/** Zone of the shop (LevelStructures R8); -1 = any, a zone the level does not have = any. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = -1))
	int32 ShopZone = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	FLevelSizeRange ShopSize;

	/** Cover on the arenas (LevelStructures R4). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FLevelCoverParams Cover;

	/** Room cores (LevelGenerationRules B2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cores")
	FLevelCoreChances Cores;

	/** Multi-tile structures of the room styles' sets (CoreEditor R5). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Structures")
	FLevelStructureChances Structures;

	/** What puzzles add to their triggers' effort: a reward's rarity rises by the efforts on the way to it (TileStates R14). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FArenaPuzzleEfforts PuzzleEfforts;

	/** What stands between the player and the branches (TileStates R35). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FLevelPowerParams Power;

	/** The puzzles opening the bonuses; their difficulty sets the bonus rarity (ArenaPuzzles R3, R4, R10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena")
	FArenaPuzzleRollParams Puzzles;
};
