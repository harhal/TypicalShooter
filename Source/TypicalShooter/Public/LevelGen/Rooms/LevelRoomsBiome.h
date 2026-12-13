// What a biome builds a layered level from (LevelRooms R9, R14, R20, R21): pieces, door / mechanism classes, arena waves,
// the boss. Part of ULevelBiome.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/LevelVisualTheme.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/Puzzles/ArenaDestructibleVariant.h"
#include "Shop/LevelShopBiome.h"
#include "LevelRoomsBiome.generated.h"

class AEnemyCharacter;
class ALevelDoor;
class ALevelLift;
class ALevelCover;
class ALevelMechanism;
class AArenaPuzzle;
class AArenaPuzzleTrigger;
class ULevelArenaStyle;
class ULevelTileSet;

/** Floor of the cells of one room kind (themed arenas, elevators). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelRoomFloor
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	ELevelRoomKind Kind = ELevelRoomKind::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Prefab;
};

/** Waves of one arena fight. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelArenaWaves
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FEnemyWave> Waves;
};

/** An arena style a biome can give its arenas, with its weight (Run R12). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelArenaStyleEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TObjectPtr<const ULevelArenaStyle> Style;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms", meta = (ClampMin = 0))
	float Weight = 1.f;
};

/** A biome's own version of a room style (LevelGenerationRules A10): the same tiles, other floors, say. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelRoomStyleOverride
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TObjectPtr<const ULevelArenaStyle> Style;

	/** Laid over the style's theme: what it sets (materials, colours) replaces the style's. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	FLevelVisualTheme Theme;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms", meta = (InlineEditConditionToggle))
	bool bBlendWeight = false;

	/** Replaces the style's BlendWeight over the biome's theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms", meta = (EditCondition = "bBlendWeight", ClampMin = 0, ClampMax = 1))
	float BlendWeight = 1.f;

	/** Replaces the style's tile set; none = the style's. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TObjectPtr<const class ULevelTileSet> TileSet;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelRoomsBiome
{
	GENERATED_BODY()

	/** Tiles of the pieces and corridor niches (LevelTiles R3); a role without a fitting tile takes the fields below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TObjectPtr<const ULevelTileSet> TileSet;

	/** A cell's floor, origin = the cell's floor centre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Floor;

	/** Floors replacing Floor in rooms of a kind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FLevelRoomFloor> KindFloors;

	/** Stairs: origin = the lower cell's floor centre, rising one layer towards +X. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Ramp;

	/** A face: origin = the middle of the face on the floor, +X out of the cell. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Wall;

	/** A wall with an opening for a door, placed like Wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Doorway;

	/** A corridor floor stripe (R22): origin = the cell's floor centre, running towards +X to the face. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Stripe;

	/** A corridor stripe ending at a door, placed like Stripe: marks the door. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> DoorStripe;

	/** A chamfer wall cutting a corner off a corridor cell (LevelStructures R1): origin = the wall's middle on the floor, +X
	 *  into the corridor, 100 cm long along Y and one layer high (scaled to the chamfer). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Chamfer;

	/** A railing on an overlook face, placed like Wall (LevelStructures R12); None = ALevelRailing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Railing;

	/** A grated floor, placed like Floor (LevelStructures R13); None = ALevelGrate. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Grate;

	/** Wall decor in cut corridor corners (LevelStructures R1a): a niche prefab filling a gap in a chamfer, origin = the
	 *  gap's middle on the floor, +X into the corridor, going back along -X; not scaled. A grey niche (ALevelGreyNiche)
	 *  takes the rolled width and depth (D6), other prefabs keep their own size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<TSoftClassPtr<AActor>> CorridorWallDecor;

	/** Share of the chamfers long enough for a niche that get one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms", meta = (ClampMin = 0, ClampMax = 1))
	float CorridorDecorShare = 0.7f;

	/** Width of the gap a niche fills, cm, rolled per niche between Min and Max (D6). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms", meta = (ClampMin = 0))
	float CorridorDecorMinWidth = 110.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms", meta = (ClampMin = 0))
	float CorridorDecorMaxWidth = 220.f;

	/** Depth of a niche behind its chamfer, cm, rolled per niche and cut to the room in the corner (D6). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms", meta = (ClampMin = 0))
	float CorridorDecorMinDepth = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms", meta = (ClampMin = 0))
	float CorridorDecorMaxDepth = 150.f;

	/** Thickness of a niche's walls, cm (ALevelGreyNiche::WallThickness). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms", meta = (ClampMin = 0))
	float CorridorDecorWallThickness = 40.f;

	/** None = ALevelDoor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<ALevelDoor> DoorClass;

	/** Platform of a lift shaft (LevelStructures R2a); None = ALevelLift. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<ALevelLift> LiftClass;

	/** What the shop sells and for how much (LevelStructures R9). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	FLevelShopBiome Shop;

	/** Arena cover (LevelStructures R3); None = ALevelCover. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<ALevelCover> CoverClass;

	/** Slab cover length as a share of the hex side: the rest is a way round its ends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms", meta = (ClampMin = 0.1, ClampMax = 1))
	float CoverLengthShare = 0.5f;

	/** None = ALevelMechanism. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<ALevelMechanism> MechanismClass;

	/** Each arena plays one of these, picked by the level seed (R9); used by arenas without a style. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FLevelArenaWaves> ArenaWavePool;

	/** Styles of the big arenas, picked per arena by the level seed (Run R12); empty = ArenaWavePool. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FLevelArenaStyleEntry> BigArenaStyles;

	/** Styles of the small arenas; empty = ArenaWavePool. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FLevelArenaStyleEntry> SmallArenaStyles;

	/** Styles of the normal rooms (LevelGenerationRules A9): theme and tiles only; empty = the biome's look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FLevelArenaStyleEntry> NormalRoomStyles;

	/** Styles of the shop; empty = the biome's look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FLevelArenaStyleEntry> ShopStyles;

	/** Styles of the reward rooms; empty = the biome's look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FLevelArenaStyleEntry> RewardRoomStyles;

	/** This biome's versions of styles (LevelGenerationRules A10); a style without one is used as it is. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FLevelRoomStyleOverride> StyleOverrides;

	/** Comes out of a bonus elevator (R14) and as a puzzle's boss follow-up (ArenaPuzzles R4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AEnemyCharacter> BossClass;

	/** Puzzle triggers by kind (ArenaPuzzles R2); none = AArenaTargetTrigger / AArenaDestructibleTrigger / AArenaButtonTrigger. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzles")
	TSoftClassPtr<AArenaPuzzleTrigger> TargetTrigger;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzles")
	TSoftClassPtr<AArenaPuzzleTrigger> DestructibleTrigger;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzles")
	TSoftClassPtr<AArenaPuzzleTrigger> ButtonTrigger;

	/** Looks of the destructible trigger by weight, unless the arena's style has its own (PuzzleSlots R11); none = the
	 * trigger class's own look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzles")
	TArray<FArenaDestructibleVariant> DestructibleVariants;

	/** The puzzle with its lamps (ArenaPuzzles R8); none = AArenaPuzzle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzles")
	TSoftClassPtr<AArenaPuzzle> PuzzleClass;

	const TSoftClassPtr<AActor>& GetFloor(const ELevelRoomKind Kind) const
	{
		const FLevelRoomFloor* Found = KindFloors.FindByPredicate([Kind](const FLevelRoomFloor& Item) { return Item.Kind == Kind; });
		return Found && !Found->Prefab.IsNull() ? Found->Prefab : Floor;
	}
};
