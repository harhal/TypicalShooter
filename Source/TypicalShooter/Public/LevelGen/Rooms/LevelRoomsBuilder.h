// Generates a layered level (LevelRooms) from a biome and builds it in the world: static pieces on every machine, doors,
// elevator exits and (server) the gameplay actors; using an exit rebuilds in place with the next level's parameters.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/Tiles/LevelSlotKind.h"
#include "LevelGen/LevelParams.h"
#include "LevelGen/LevelThemeColors.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelRoomCores.h"
#include "LevelGen/Rooms/LevelRoomStructures.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelRoomsBuilder.generated.h"

class AItemsContainer;
class ALevelArena;
class ALevelBonusElevator;
class ALevelDoor;
class ALevelElevatorCab;
class ALevelCover;
class ALevelShopOffer;
class ALevelExit;
class ALevelMechanism;
class AArenaPuzzle;
class AArenaPuzzleTrigger;
class ULevelArenaStyle;
class ULevelRoomStyle;
class ULevelBiome;
class ULevelCoreTile;
class ULevelStructureTile;
class ULevelLayoutProfile;
class URunDefinition;
class UStaticMeshComponent;
struct FRunLevel;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRunCompletedDynamic);

/** A source of a reward point's power (TileStates R24, R38b). */
USTRUCT()
struct FLevelRewardLink
{
	GENERATED_BODY()

	/** Index into the layout's rewards. */
	UPROPERTY()
	int32 Reward = INDEX_NONE;

	UPROPERTY()
	TObjectPtr<class ULevelStateComponent> Source;
};

UCLASS()
class TYPICALSHOOTER_API ALevelRoomsBuilder : public AActor
{
	GENERATED_BODY()

public:
	/** Tag on spawned static pieces. */
	static const FName PieceTag;

	ALevelRoomsBuilder();

	/** The run this builder plays: its levels choose the biomes and levels; none = Biome and NextLevelOptions (Run R2, R6). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	TObjectPtr<const URunDefinition> Run;

	/** Without a run: the first level's biome; with a run: set from the run. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	TObjectPtr<const ULevelBiome> Biome;

	/** Without a run: the first level's shape; none = Rooms as it is. A run's levels have their own (BiomeSettings R12). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	TObjectPtr<const ULevelLayoutProfile> LayoutProfile;

	/** The current level's shape, set from its layout profile. */
	UPROPERTY(Transient, BlueprintReadWrite, Category = "Level Generation")
	FLevelRoomsParams Rooms;

	/** Seed of the first level; 0 = random. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	int32 Seed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	bool bGenerateOnBeginPlay = true;

	/** Where the exits may lead: each exit takes one, different ones while there are enough; empty = this biome and rooms. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	TArray<FLevelParams> NextLevelOptions;

	/** Server: generates a layout with InSeed (0 = random), builds it and moves the players to the entrance. */
	UFUNCTION(BlueprintCallable, Category = "Level Generation")
	bool GenerateAndBuild(int32 InSeed);

	/** Destroys everything the last build spawned. */
	UFUNCTION(BlueprintCallable, Category = "Level Generation")
	void Clear();

	/** Floor centre of the entrance elevator. */
	UFUNCTION(BlueprintPure, Category = "Level Generation")
	FVector GetEntranceLocation() const;

	UFUNCTION(BlueprintPure, Category = "Level Generation")
	int32 GetLevelNumber() const { return LevelNumber; }

	UFUNCTION(BlueprintPure, Category = "Level Generation")
	int32 GetRunSeed() const { return RunSeed; }

	/** Number of the built level in the run (1-based); 0 without a run. Also on clients. */
	UFUNCTION(BlueprintPure, Category = "Level Generation")
	int32 GetRunLevelNumber() const { return BuildInfo.RunLevelNumber; }

	/** Server: an exit of the run's last level was used; a new run starts right after (Run R5). */
	UPROPERTY(BlueprintAssignable, Category = "Level Generation")
	FOnRunCompletedDynamic OnRunCompleted;

	FSimpleMulticastDelegate& GetRunCompletedDelegate() { return RunCompleted; }

	/** Loot and enemy level of the built level. Also on clients. */
	UFUNCTION(BlueprintPure, Category = "Level Generation")
	int32 GetDifficultyLevel() const { return BuildInfo.Level; }

	/** Client: generates the layout of Info and builds its static pieces; a build number already applied is ignored. */
	void ApplyBuildInfo(const FLevelBuildInfo& Info);
	const FLevelBuildInfo& GetBuildInfo() const { return BuildInfo; }

	const FLevelRoomLayout& GetLayout() const { return Layout; }
	const FLevelRoomGeometry& GetGeometry() const { return Geometry; }
	const TArray<TObjectPtr<AActor>>& GetPieces() const { return Pieces; }
	/** The theme's sky around the level (BiomeSettings R4); hidden / none without a sky material. */
	UStaticMeshComponent* GetSkySphere() const { return SkySphere; }
	/** Server: a door actor per layout door (nullptr for stairs), by layout door index. */
	const TArray<TObjectPtr<ALevelDoor>>& GetDoors() const { return Doors; }
	/** Server: the cabs of the entrance, the main exit and the bonus elevator shafts, in this order (LevelGenerationRules A2, A3a). */
	const TArray<TObjectPtr<ALevelElevatorCab>>& GetElevatorCabs() const { return ElevatorCabs; }
	/** Server: a cover actor per layout cover (LevelStructures R4), in layout order; null without a cover tile. */
	const TArray<TObjectPtr<ALevelCover>>& GetCovers() const { return Covers; }
	/** Server: the shop's offers (LevelStructures R9). */
	const TArray<TObjectPtr<ALevelShopOffer>>& GetShopOffers() const { return ShopOffers; }
	/** Server: a mechanism per layout mechanism spot. */
	const TArray<TObjectPtr<ALevelMechanism>>& GetMechanisms() const { return Mechanisms; }
	/** Server: an arena actor per arena block, in block order. */
	const TArray<TObjectPtr<ALevelArena>>& GetArenas() const { return Arenas; }
	/** The rooms' cores (LevelGenerationRules B2), on clients too; Core indexes GetCores(). */
	const TArray<FLevelCorePlacement>& GetCorePlacements() const { return CorePlacements; }
	const TArray<TObjectPtr<const ULevelCoreTile>>& GetCores() const { return Cores; }
	/** Where a core's prefab stands: its anchor cell, turned by its rotation. */
	FTransform GetCoreTransform(const FLevelCorePlacement& Placement) const;
	/** A core stands on Cell. */
	bool IsCoreCell(const FLevelCell& Cell) const;
	/** The multi-tile structures (CoreEditor R5), on clients too; Structure indexes GetStructures(). */
	const TArray<FLevelStructurePlacement>& GetStructurePlacements() const { return StructurePlacements; }
	const TArray<TObjectPtr<const ULevelStructureTile>>& GetStructures() const { return Structures; }
	/** Server: arenas of corridors / normal rooms hosting reward room puzzles. */
	const TArray<TObjectPtr<ALevelArena>>& GetBlockArenas() const { return BlockArenas; }
	/** Which tile took each cell (TileOccupancy), on clients too. */
	const FLevelCellOccupancy& GetOccupancy() const { return Occupancy; }
	/** Cells of the spawn point tiles (LevelGenerationRules B4a), on clients too. */
	const TArray<FLevelCell>& GetSpawnTileCells() const { return SpawnTileCells; }
	/** By fight block: the spawn point tiles its arena style wants (TileOccupancy R4a) less its core's SpawnPoint cells (CoreEditor R2). */
	TMap<int32, int32> GetSpawnTileCounts() const;
	/** Cells of the reward point tiles (B4a), on clients too; a reward whose cell a core took has its tile nearby. */
	const TArray<FLevelCell>& GetRewardTileCells() const { return RewardTileCells; }
	/**
	 * Where a layout reward's container stands (B7): its room core's reward points in turn, else the reward point tile on
	 * its cell, else (and for bonus elevators) the cell's centre.
	 */
	FVector GetRewardLocation(int32 RewardIndex) const;
	/** The reward point Layout.Rewards[RewardIndex] is given out at: its room core's, else its reward point tile's; nullptr
	 *  without one (no reward then, BiomeSettings R17) and for a bonus elevator's, which its exit gives out. */
	class ULevelRewardPointComponent* GetRewardPoint(int32 RewardIndex) const;
	/** World spawn points of a block's tiles and core (B6). */
	TArray<FTransform> GetSpawnPoints(int32 Block) const { return SpawnPoints.FindRef(Block); }
	/** Server: by the layout's bonus elevators. */
	const TArray<TObjectPtr<ALevelBonusElevator>>& GetBonusElevators() const { return BonusElevators; }
	/** Server: the main exit first, then the bonus elevators' exits. */
	const TArray<TObjectPtr<ALevelExit>>& GetExits() const { return Exits; }
	/** The style of Block, null if it has none (or no such block); exit lifts: the destination's (RunBiomes R8). */
	const ULevelRoomStyle* GetRoomStyle(int32 Block) const;
	/** Server: a puzzle per layout puzzle, by index (ArenaPuzzles); null where its reward room's wall became destructible
	 *  instead (no slots, LevelGenerationRules A8). */
	const TArray<TObjectPtr<AArenaPuzzle>>& GetPuzzles() const { return Puzzles; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void BuildPieces(const FLevelRoomLayout& Built, const FVector& Origin);
	/** A piece actor beside the layout's (decor, lights): tagged, owned, kept in Pieces. */
	AActor* SpawnPiece(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform);
	/** A style per block by the level seed, on clients too: the pieces depend on it (Run R12, BiomeSettings R5). */
	void PickRoomStyles();
	/** Exit lift blocks in the elevator style of the biome their exit leads to (RunBiomes R8); none: their own. */
	void ApplyExitLiftStyles();
	/** Cores of the biome's styles' tile sets placed in the rooms by the level seed; they take their cells (B2, B5). */
	void PlaceCores();
	/** The placed cores as pieces, in their room's look; their spawn points go to SpawnPoints. */
	void SpawnCores();
	/** Each block's room style's tile set (null without a style), on every machine. */
	TArray<const ULevelTileSet*> GetBlockTileSets() const;
	/** Structures of the styles' sets placed in arenas and corridors after the cores; they take their cells (CoreEditor R5). */
	void PlaceStructures();
	/** The placed structures' parts as pieces, in their room's look. */
	void SpawnStructures();
	/** Spawn point tiles on the fight blocks' cells apart from the cores (B4a); their points go to SpawnPoints. */
	void SpawnPointTiles();
	/** Reward point tiles of the rewards their room's core has no point for (B4a), on their cells or the nearest free ones (TileOccupancy R4). */
	void SpawnRewardTiles();
	/** A point tile of the room's tile set for TileRole at Cell (null if the set has none), in the room's look. */
	AActor* SpawnPointTile(ELevelTileRole TileRole, const FLevelCell& Cell, int32 TileSeed);
	/**
	 * Prefab of an actor tile (a door, an exit, a mechanism, a container...) from Style's set, null + ReportMissingTile without one.
	 * Index = the actor's number among those of its role: the pick's seed. States: what its place needs (TileStateNeeds).
	 */
	UClass* PickActorTile(ELevelTileRole TileRole, const ULevelRoomStyle* Style, int32 Index, int32 States = 0);

	/** A door's tile: its place needs the states its role and the fights beside it ask (TileStates R13). */
	UClass* PickDoor(int32 Index);

	/** Prefab of a slot object of Kind from Style's set (BiomeSettings R18), by weight from the level's seed and Index; null +
	 *  a warning without one. */
	UClass* PickSlotObject(ELevelSlotKind Kind, const ULevelRoomStyle* Style, int32 Index);
	/** The Mechanism tile of Layout.Mechanisms[Index], of the block it stands in. */
	UClass* PickMechanism(int32 Index);
	/** Layout.Rewards[Index] for an arena or a bonus elevator to activate. */
	struct FLevelArenaReward MakeReward(int32 Index) const;
	/** What the mechanisms' tiles take -> the layout's spots (the rewards' rarity counts it). */
	/** The efforts of the picked mechanisms, triggers and walls into the layout: the rewards' rarity counts them (TileStates R14). */
	void ReadEfforts();
	/** The mechanisms at doors in the slots of their doors (BiomeSettings R19); no slot on their side: the place works without
	 * one (TileStates R31). */
	void PlaceDoorMechanisms();
	/** A door whose source found no place: an open way, as in the working level (TileStates R31); walls and shafts stay. */
	void OpenWithoutPower(int32 Door);
	/** Puzzles that found no slots or have no slot object: no triggers, what they would open works without them (TileStates R31). */
	void DropPuzzlesWithoutTriggers();
	bool FindDoorMechanismPlace(const struct FLevelMechanismSpot& Spot, FTransform& OutPlace);
	/** The mechanisms of the PowerMechanisms puzzles in the slots planned for them (PlanPuzzleSlots). */
	void PlacePuzzleMechanisms();
	/** The set a door comes from: an arena's wins over its neighbour's, like its walls (BiomeSettings R13). */
	const ULevelRoomStyle* GetDoorStyle(const FLevelDoor& Door) const;
	/** Warns once per role and build: the style's set has no usable tile of Role, such pieces are left out (BiomeSettings R13). */
	void ReportMissingTile(ELevelTileRole TileRole, const ULevelRoomStyle* Style, int32 States = 0);
	/** Adds the spawn points of a spawned point tile / core to its block. */
	void AddSpawnPoints(int32 Block, const AActor& Piece);
	/** The style of Block if it is an arena style. */
	const ULevelArenaStyle* GetArenaStyle(int32 Block) const;
	/** The style of the block the piece belongs to; a wall or doorway of a block without one takes the other side's. */
	const ULevelRoomStyle* GetPieceStyle(const struct FLevelRoomPiece& Piece) const;
	/** The colours of the biome's theme (none without a theme). */
	FLevelThemeColors GetThemeColors() const;
	/** The theme's tint on the world's directional lights (Run R17). */
	void ApplyLights();
	/** The theme's sky material with its colours on the sky sphere; none = the map's own sky. */
	void ApplySky();
	/** The puzzles fitted to their block's slots (LevelGenerationRules B8), then their trigger places in the slots of the
	 * placed tiles, pillars and cores (PuzzleSlots R7, R8). */
	void PlanPuzzleSlots(const TArray<struct FLevelRoomPiece>& Built, const class FLevelPieceSpawner& Spawner);
	/** One pass of PlanPuzzleSlots over the arena's cells of one tier (0 quiet, 1 by a door, 2 something stands there): the
	 * tile, cover and core slots. */
	void PlanSlotPass(int32 Block, int32 Tier, const TMap<FLevelCell, int32>& CellTiers, const TArray<struct FLevelRoomPiece>& Built,
		const class FLevelPieceSpawner& Spawner, const TArray<struct FPuzzleSlotDecorOption>& Options,
		const TArray<int32>& PuzzleIndices, TArray<struct FPuzzleSlotNeed>& Rest, FRandomStream& Random);
	/** The block's placed tiles, covers and cores that carry trigger slots. Tier < 0: every tier. */
	TArray<struct FPuzzleSlotCarrier> GatherSlotCarriers(int32 Block, int32 Tier, const TMap<FLevelCell, int32>& CellTiers,
		const TArray<struct FLevelRoomPiece>& Built, const class FLevelPieceSpawner& Spawner) const;
	void SetUpDoors();
	/** Server: a cab at the door's layer of the entrance and the main exit shafts (LevelGenerationRules A2). */
	void SetUpElevatorCabs();
	/** Server: the cab of exit ExitIndex's shaft leaves for its far end; returns the ride's seconds (0 without a cab). */
	float DepartExitCab(int32 ExitIndex);
	/** The shaft block of exit ExitIndex (the main exit, then the bonus elevators); INDEX_NONE if none. */
	int32 GetExitShaft(int32 ExitIndex) const;
	/** Every player's pawn stands at the door of exit ExitIndex's shaft (LevelGenerationRules A4c). */
	bool AreAllPlayersAtExit(int32 ExitIndex) const;
	/** Server: the pending exit's cab leaves once every player is in, else the exit waits and checks again. */
	void TryDepartPendingExit();
	/** Server: cover on the arenas (LevelStructures R4). */
	void SetUpCover();
	/** Server: the cover actors in the cells beside Cell (same layer). */
	TArray<const ALevelCover*> GetCoversBeside(const FLevelCell& Cell) const;
	/** Server: every pillar drawn to the cover beside it (TileOccupancy R3b). */
	void MagnetPillars();
	/** Class (a cover / pillar tile of the room's set, null without one) and place of Layout.Covers[Index] (PuzzleSlots R4). */
	UClass* GetCoverClass(int32 Index) const;
	FTransform GetCoverTransform(int32 Index) const;
	/** Server: the shop's offers (LevelStructures R9). */
	void SetUpShop();
	/** Mechanisms on their spots (R12); a bypass mechanism powers its door. */
	void SetUpMechanisms();
	/** nullptr without its tile in the set (BiomeSettings R13), as for SpawnPuzzle and SpawnTrigger. */
	ALevelMechanism* SpawnMechanism(int32 Index);
	/** An arena on every arena block: waves from the biome's pool (by the level seed), its doors, rewards, reward room walls (R9, R10). */
	void SetUpArenas();
	/** The walls of reward rooms without a source become destructible (LevelGenerationRules A8, TileStates R31). */
	void MakeWallsDestructible();
	/** Layout.Rewards[Reward] is opened by a puzzle that has triggers. */
	bool HasPuzzle(int32 Reward) const;
	/** Mechanisms power their elevators, puzzles their mechanisms (TileStates R29, R33). */
	void LinkMechanisms();
	ALevelArena* SpawnArena(int32 Block, FRandomStream& Random, FRandomStream& StyleRandom, bool bOnlyFollowUps = false);
	/** A follow-up-only arena (ALevelArena::bOnlyFollowUps) on every corridor / normal room hosting a puzzle or a reward (A7). */
	void SetUpBlockArenas();
	/** A style of the biome for the arena's kind and the waves rolled from it at the enemy level; none = keep the pool's. */
	void ApplyArenaStyle(ALevelArena& Arena, int32 Block, FRandomStream& Random) const;
	/** The boss of bonus elevators and boss follow-ups: the biome's elevator style's. */
	TSubclassOf<class AEnemyCharacter> GetBossClass() const;
	/** A bonus elevator on every bonus elevator spot: its mechanisms, door, exit (closed), boss, reward (R11). */
	void SetUpBonusElevator(const struct FLevelBonusElevator& Spot, ALevelExit* Exit, FRandomStream& Random);
	/** The arena actor of an arena block; nullptr if none. */
	ALevelArena* FindArena(int32 Block) const;
	/** A puzzle per layout puzzle: its triggers in their planned slots (PuzzleTriggerSpots), its mechanisms, follow-up; solved, it powers
	 * what it opens (ArenaPuzzles R9, TileStates R10). */
	void SetUpPuzzles();
	AArenaPuzzle* SpawnPuzzle(int32 Index);
	/** Index = the trigger's number in the level. */
	UClass* PickTrigger(EArenaTriggerKind Kind, int32 Block, int32 Index);
	AArenaPuzzleTrigger* SpawnTrigger(EArenaTriggerKind Kind, const FTransform& Transform, int32 Block);
	/** Where the puzzle's actor stands: in its block before the door it opens (the door's lamps show the sources of their side,
	 * TileStates R38d), at the mechanism it powers, at the reward point of an upgraded reward. */
	FVector GetPuzzleLocation(int32 Index) const;
	/** The door Puzzle opens (a bypass, a reward room's wall, an elevator's); INDEX_NONE if none. */
	int32 FindPuzzleDoor(const struct FLevelArenaPuzzle& Puzzle) const;
	/** The bonus elevator of a shaft block; nullptr if none. */
	ALevelBonusElevator* FindBonusElevator(int32 Block) const;
	/** Server: Source powers the reward point of Layout.Rewards[Reward]; its lamps show it on every machine. */
	void LinkReward(int32 Reward, class ULevelStateComponent& Source);
	/** The power lamps at the linked reward points show their sources. */
	void ShowRewardLinks() const;
	TArray<FEnemyWave> MakeFollowUpWaves(EArenaPuzzleFollowUp FollowUp, const ALevelArena* Arena) const;
	/** The state of what Puzzle opens: a bypass, a reward room's wall or a bonus elevator. */
	class ULevelStateComponent* FindPuzzleTarget(const struct FLevelArenaPuzzle& Puzzle) const;
	/** An exit in the main exit elevator, open from the start (R6, R11). */
	void SetUpExits();
	ALevelExit* SpawnExit(int32 Elevator, const FLevelParams& Params);
	/** A fight in the room the shaft's door leads to seals its exit (TileStates R22). */
	void SealExitInFights(ALevelExit& Exit, int32 Shaft) const;
	TArray<FLevelParams> GetShuffledOptions() const;
	/** Run level by 0-based index; nullptr without a run or past its end. */
	const FRunLevel* GetRunLevel(int32 Index) const;
	/** The first run's seed: Seed if set, else the travel URL's RunSeed (GameLoop R9), else random. */
	int32 GetStartRunSeed() const;
	/** Server, run start: the first run level's biome (by the run seed) and level. */
	void StartRun();
	/** Next level parameters per exit (main, then bonus): from the next run level, else GetShuffledOptions. */
	TArray<FLevelParams> GetExitOptions() const;
	/** Per exit of the next run level: unvisited biomes, the main exit first (a repeat only if none is left for it). */
	TArray<const ULevelBiome*> PickExitBiomes(const FRunLevel& Next, int32 ExitCount, FRandomStream& Random) const;
	/** A run exit leading to no biome (none left for it) is broken: it never leaves the level (RunBiomes R9). */
	void BreakIfLeadsNowhere(ALevelExit& Exit) const;
	/** The option of exit ExitIndex (0 = main, then the bonus elevators) among Options. */
	static const FLevelParams& GetExitOption(const TArray<FLevelParams>& Options, int32 ExitIndex);
	/** Per exit: the biome GetExitOptions leads it to. */
	TArray<TObjectPtr<const ULevelBiome>> MakeExitBiomes() const;
	void FillRunBuildInfo();
	/** The finale (RunBiomes R10): its arena's won fight completes the run. */
	void SetUpFinale();
	/** The finale arena's fight: the boss of the biome's lift style alone. */
	TArray<struct FEnemyWave> MakeFinaleWaves() const;
	/** Every exit of the run's last level completes the run. */
	TArray<FLevelParams> MakeRunEndOptions(int32 ExitCount) const;
	/** Server: broadcasts the run's end and starts a new run with the next run seed on its first level. */
	void CompleteRun();
	/** Level of the level's loot: the run level's level, without a run the biome's LootLevel (Run R7). */
	int32 GetLootLevel() const;
	/** Level of the level's enemies: the run level's level, 1 without a run (Run R8). */
	int32 GetEnemyLevel() const;
	void MovePlayersToEntrance() const;
	void OnExitUsed(const ALevelExit* Exit);
	void TravelThroughPendingExit();

	UFUNCTION()
	void OnRep_BuildInfo();
	UFUNCTION()
	void OnRep_RewardLinks();

	UPROPERTY(ReplicatedUsing = OnRep_BuildInfo)
	FLevelBuildInfo BuildInfo;

	/** Reward points are parts of static tiles: their sources replicate here. */
	UPROPERTY(ReplicatedUsing = OnRep_RewardLinks)
	TArray<FLevelRewardLink> RewardLinks;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> Pieces;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelDoor>> Doors;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> SkySphere;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelElevatorCab>> ElevatorCabs;

	/** During a rebuild through an exit: that exit's cab, kept as the new entrance cab (LevelGenerationRules A4a). */
	UPROPERTY(Transient)
	TObjectPtr<ALevelElevatorCab> CarriedCab;

	FTimerHandle DepartureTimer;

	/** Players are looked for in a waiting exit's cab this often. */
	static constexpr float DepartureCheckInterval = 0.25f;

	/** Share of an exit cab's ride after which the next level is built (the rest of the ride goes on in it). */
	static constexpr float RebuildRideShare = 0.5f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelCover>> Covers;

	/** Slot kinds PickSlotObject has warned about for this build. */
	TSet<ELevelSlotKind> ReportedMissingObjects;

	/** Roles ReportMissingTile has warned about for this build. */
	TSet<ELevelTileRole> ReportedMissingTiles;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelShopOffer>> ShopOffers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelExit>> Exits;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelMechanism>> Mechanisms;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelArena>> Arenas;
	/** Arenas of corridors / normal rooms hosting reward room puzzles (SetUpBlockArenas). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelArena>> BlockArenas;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelBonusElevator>> BonusElevators;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AArenaPuzzle>> Puzzles;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AArenaPuzzleTrigger>> PuzzleTriggers;

	/** The core tiles of the biome's styles' tile sets, in set order (FLevelCorePlacement::Core indexes them). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<const ULevelCoreTile>> Cores;

	TArray<FLevelCorePlacement> CorePlacements;

	/** The structure tiles of the styles' tile sets (FLevelStructurePlacement::Structure indexes them). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<const ULevelStructureTile>> Structures;

	TArray<FLevelStructurePlacement> StructurePlacements;

	/** The cells the tiles took, claimed in the order structure, cores, reward points, spawn points, cover (TileOccupancy R2). */
	FLevelCellOccupancy Occupancy;

	TArray<FLevelCell> SpawnTileCells;
	TArray<FLevelCell> RewardTileCells;
	/** By block: world reward points of its core. */
	TMap<int32, TArray<TWeakObjectPtr<ULevelRewardPointComponent>>> CoreRewardPoints;
	/** By layout reward: the world reward point of its reward tile. */
	TMap<int32, TWeakObjectPtr<ULevelRewardPointComponent>> TileRewardPoints;
	/** By block: world spawn points of its point tiles and core. */
	TMap<int32, TArray<FTransform>> SpawnPoints;

	/** By block (LevelRoomStyles::Pick; exit lifts: ApplyExitLiftStyles). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<const ULevelRoomStyle>> RoomStyles;

	/** Per exit (main, then bonus): the biome it leads to (FLevelBuildInfo::ExitBiomes). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<const ULevelBiome>> ExitBiomes;


	/** By layout mechanism: the slot it stands in. */
	TArray<FTransform> MechanismPlaces;
	/** By layout puzzle: where its triggers stand (PuzzleSlots R7). */
	TArray<TArray<FTransform>> PuzzleTriggerSpots;

	FLevelRoomLayout Layout;
	FLevelRoomGeometry Geometry;
	int32 AppliedBuildNumber = 0;
	int32 RunSeed = 0;
	int32 LevelNumber = 0;

	/** Server: the biomes of this run's levels so far; exits never lead back to them (RunBiomes R9). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<const ULevelBiome>> VisitedBiomes;
	int32 DifficultyLevel = 1;
	FSimpleMulticastDelegate RunCompleted;
	int32 PendingExit = INDEX_NONE;

	/** An exit stands this far inside its elevator from the wall it covers. */
	static constexpr float ExitInset = 20.f;
};
