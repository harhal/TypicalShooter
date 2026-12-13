// Generates a layered level (LevelRooms) from a biome and builds it in the world: static pieces on every machine, doors,
// elevator exits and (server) the gameplay actors; using an exit rebuilds in place with the next level's parameters.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/LevelParams.h"
#include "LevelGen/LevelVisualTheme.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelArenaWallNiches.h"
#include "LevelGen/Rooms/LevelRoomCores.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelRoomsBuilder.generated.h"

class AItemsContainer;
class ALevelArena;
class ALevelBonusElevator;
class ALevelDoor;
class ALevelLift;
class ALevelElevatorCab;
class ALevelCover;
class ALevelShopOffer;
class ALevelExit;
class ALevelMechanism;
class AArenaPuzzle;
class AArenaPuzzleTrigger;
class ULevelArenaStyle;
class ULevelBiome;
class ULevelCoreTile;
class URunDefinition;
struct FRunLevel;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRunCompletedDynamic);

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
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
	/** Server: a door actor per layout door (nullptr for stairs), by layout door index. */
	const TArray<TObjectPtr<ALevelDoor>>& GetDoors() const { return Doors; }
	/** Server: a lift per lift stairs (LevelStructures R2a), in layout door order. */
	const TArray<TObjectPtr<ALevelLift>>& GetLifts() const { return Lifts; }
	/** Server: the cabs of the entrance, the main exit and the bonus elevator shafts, in this order (LevelGenerationRules A2, A3a). */
	const TArray<TObjectPtr<ALevelElevatorCab>>& GetElevatorCabs() const { return ElevatorCabs; }
	/** Server: a cover actor per layout cover (LevelStructures R4), in layout order. */
	const TArray<TObjectPtr<ALevelCover>>& GetCovers() const { return Covers; }
	/** Server: the shop's offers (LevelStructures R9). */
	const TArray<TObjectPtr<ALevelShopOffer>>& GetShopOffers() const { return ShopOffers; }
	/** Server: a mechanism per layout mechanism spot. */
	const TArray<TObjectPtr<ALevelMechanism>>& GetMechanisms() const { return Mechanisms; }
	/** Server: containers holding the mechanisms' keys, by layout mechanism spot (nullptr without a key block). */
	const TArray<TObjectPtr<AItemsContainer>>& GetKeyContainers() const { return KeyContainers; }
	/** Server: an arena actor per arena block, in block order. */
	const TArray<TObjectPtr<ALevelArena>>& GetArenas() const { return Arenas; }
	/** The rooms' cores (LevelGenerationRules B2), on clients too; Core indexes GetCores(). */
	const TArray<FLevelCorePlacement>& GetCorePlacements() const { return CorePlacements; }
	const TArray<TObjectPtr<const ULevelCoreTile>>& GetCores() const { return Cores; }
	/** Where a core's prefab stands: its anchor cell, turned by its rotation. */
	FTransform GetCoreTransform(const FLevelCorePlacement& Placement) const;
	/** A core stands on Cell. */
	bool IsCoreCell(const FLevelCell& Cell) const;
	/** Server: arenas of corridors / normal rooms hosting reward room puzzles. */
	const TArray<TObjectPtr<ALevelArena>>& GetBlockArenas() const { return BlockArenas; }
	/** Cells of the spawn point tiles (LevelGenerationRules B4a), on clients too. */
	const TArray<FLevelCell>& GetSpawnTileCells() const { return SpawnTileCells; }
	/** Cells of the reward point tiles (B4a), on clients too. */
	const TArray<FLevelCell>& GetRewardTileCells() const { return RewardTileCells; }
	/**
	 * Where a layout reward's container stands (B7): its room core's reward points in turn, else the reward point tile on
	 * its cell, else (and for bonus elevators) the cell's centre.
	 */
	FVector GetRewardLocation(int32 RewardIndex) const;
	/** World spawn points of a block's tiles and core (B6). */
	TArray<FTransform> GetSpawnPoints(int32 Block) const { return SpawnPoints.FindRef(Block); }
	/** Cells with arena decor or a free arena wall spot (for puzzle triggers). */
	TArray<FLevelCell> GetArenaWallCells() const;
	/** Server: by the layout's bonus elevators. */
	const TArray<TObjectPtr<ALevelBonusElevator>>& GetBonusElevators() const { return BonusElevators; }
	/** Server: the main exit first, then the bonus elevators' exits. */
	const TArray<TObjectPtr<ALevelExit>>& GetExits() const { return Exits; }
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
	/** A style per block (nullptr off arenas) by the level seed, on clients too: the pieces' look depends on it (Run R12, R16). */
	void PickRoomStyles();
	/** Cores of the biome's tile set placed in the rooms by the level seed; cover leaves their cells (B2, B5). */
	void PlaceCores();
	/** The placed cores as pieces, in their room's look; their spawn points go to SpawnPoints. */
	void SpawnCores();
	/** Spawn point tiles on the fight blocks' cells apart from the cores (B4a); their points go to SpawnPoints. */
	void SpawnPointTiles();
	/** Reward point tiles on the reward cells of rooms whose core has no reward point (B4a). */
	void SpawnRewardTiles();
	/** A point tile of the room's tile set for TileRole at Cell (null if the set has none), in the room's look. */
	AActor* SpawnPointTile(ELevelTileRole TileRole, const FLevelCell& Cell, int32 TileSeed, const TSoftClassPtr<AActor>& Fallback);
	/** Adds the spawn points of a spawned point tile / core to its block. */
	void AddSpawnPoints(int32 Block, const AActor& Piece);
	/** The style of the arena the piece belongs to; a wall or doorway takes the arena on either side. */
	/** Look of a room with Style (none = the biome's), the biome's override included (LevelGenerationRules A10). */
	/** The style of Block, null if it has none (or no such block). */
	const ULevelArenaStyle* GetRoomStyle(int32 Block) const;
	FLevelVisualTheme GetRoomTheme(const ULevelArenaStyle* Style) const;
	const ULevelArenaStyle* GetPieceStyle(const struct FLevelRoomPiece& Piece) const;
	/** The biome's theme, blended with the arena style's on arena pieces (Run R15, R16). */
	FLevelVisualTheme GetPieceTheme(const struct FLevelRoomPiece& Piece) const;
	/** The biome's tint on the world's directional lights; a light in every arena whose style has a tint (Run R17). */
	void ApplyLights();
	/** Decor along the walls of every room and corridor (Run R14, LevelGenerationRules B11), by the level seed: ArenaDecor and the walls left free. */
	void PickArenaDecor(const TArray<struct FLevelRoomPiece>& Built);
	/** Decor on some of Spots (a cell's free walls, shuffled so the taken ones come first); returns how many took decor. */
	int32 PickWallDecor(int32 Block, const FLevelCell& Cell, TArray<ELevelCellDir>& Spots, FRandomStream& Random);
	/** Corner decor between two walls of Free, by Rooms.CornerDecorChance. */
	void PickCornerDecor(int32 Block, const FLevelCell& Cell, const TArray<ELevelCellDir>& Free, FRandomStream& Random);
	/** The puzzles fitted to their block's slots (LevelGenerationRules B8), then their trigger places in the slots of the
	 * decor / pillars / wall niches, swapping decor for decor with slots when short (PuzzleSlots R7, R8). Every machine:
	 * the swaps change the decor. */
	void PlanPuzzleSlots(const TArray<struct FLevelRoomPiece>& Built, const class FLevelPieceSpawner& Spawner);
	/** One pass of PlanPuzzleSlots over the arena's cells of one tier (0 quiet, 1 by a door, 2 something stands there): the
	 * slots of its decor, pillars and wall niches. */
	void PlanSlotPass(int32 Block, int32 Tier, const TMap<FLevelCell, int32>& CellTiers, const TArray<struct FLevelRoomPiece>& Built,
		const class FLevelPieceSpawner& Spawner, const TArray<struct FPuzzleSlotDecorOption>& Options, const TArray<const class ULevelTile*>& OptionTiles,
		const TArray<int32>& PuzzleIndices, TArray<struct FPuzzleSlotNeed>& Rest, TSet<int32>& TakenDecor, FRandomStream& Random);
	/** The tiles of the block's cells of one tier that may carry trigger slots (decor, pillars, wall niches); DecorOf gets
	 * the ArenaDecor index of each carrier (INDEX_NONE for pillars / niches). Tier < 0: every tier. */
	TArray<struct FPuzzleSlotCarrier> GatherSlotCarriers(int32 Block, int32 Tier, const TMap<FLevelCell, int32>& CellTiers,
		const TArray<struct FLevelRoomPiece>& Built, const class FLevelPieceSpawner& Spawner, TArray<int32>& DecorOf) const;
	/** ArenaDecor as pieces (a spot without a tile gave way to a trigger). */
	void SpawnArenaDecor();
	void SetUpDoors();
	/** Server: a lift in every lift shaft (LevelStructures R2a). */
	void SetUpLifts();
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
	/** Class and place of Layout.Covers[Index]: a pillar from a pillar tile if there is one (PuzzleSlots R4). */
	UClass* GetCoverClass(int32 Index) const;
	FTransform GetCoverTransform(int32 Index) const;
	/** Server: the shop's offers (LevelStructures R9). */
	void SetUpShop();
	/** Mechanisms on their spots, their keys in containers in the key blocks (R12, R17); a door mechanism unseals its door. */
	void SetUpMechanisms();
	ALevelMechanism* SpawnMechanism(const struct FLevelMechanismSpot& Spot);
	AItemsContainer* SpawnKeyContainer(const FLevelMechanismSpot& Spot, const ALevelMechanism& Mechanism, int32 KeysInBlock);
	void OnMechanismChanged(ALevelMechanism* Mechanism);
	/** An arena on every arena block: waves from the biome's pool (by the level seed), its doors, rewards, secret walls (R9, R10). */
	void SetUpArenas();
	/** A reward room's puzzle with no slots: its wall becomes destructible, no puzzle (LevelGenerationRules A8). */
	bool MakeWallDestructible(int32 Index);
	ALevelArena* SpawnArena(int32 Block, FRandomStream& Random, FRandomStream& StyleRandom, bool bOnlyFollowUps = false);
	/** A follow-up-only arena (ALevelArena::bOnlyFollowUps) on every corridor / normal room hosting a puzzle (A7). */
	void SetUpBlockArenas();
	/** A style of the biome for the arena's kind and the waves rolled from it at the enemy level; none = keep the pool's. */
	void ApplyArenaStyle(ALevelArena& Arena, int32 Block, FRandomStream& Random) const;
	/** A bonus elevator on every bonus elevator spot: its mechanisms, door, exit (closed), boss, reward (R11). */
	void SetUpBonusElevator(const struct FLevelBonusElevator& Spot, ALevelExit* Exit, FRandomStream& Random);
	/** The arena actor of an arena block; nullptr if none. */
	ALevelArena* FindArena(int32 Block) const;
	/** A puzzle per layout puzzle: its triggers in their planned slots (PuzzleTriggerSpots), its mechanisms, follow-up, lamps; solving it opens its
	 * reward (ArenaPuzzles R9). */
	void SetUpPuzzles();
	AArenaPuzzle* SpawnPuzzle(int32 Index);
	AArenaPuzzleTrigger* SpawnTrigger(EArenaTriggerKind Kind, const FTransform& Transform, int32 Block);
	/** Where a puzzle's lamp row hangs: over its reward cell, its secret wall or its elevator door. */
	FTransform GetLampTransform(const struct FLevelArenaPuzzle& Puzzle) const;
	TArray<FEnemyWave> MakeFollowUpWaves(EArenaPuzzleFollowUp FollowUp, const ALevelArena* Arena) const;
	void OnPuzzleSolved(int32 Index);
	/** A wall spot of a cell: where decor (or a trigger without a slot) stands (DecorWallShare), facing the wall. */
	FTransform GetWallSpotTransform(const FLevelCell& Cell, ELevelCellDir Dir) const;
	/** A corner spot of a cell (between faces Corner and Corner + 1): where corner decor stands, facing the corner. */
	FTransform GetCornerSpotTransform(const FLevelCell& Cell, int32 Corner) const;
	/** An exit in the main exit elevator, open from the start (R6, R11). */
	void SetUpExits();
	ALevelExit* SpawnExit(int32 Elevator, const FLevelParams& Params);
	TArray<FLevelParams> GetShuffledOptions() const;
	/** Run level by 0-based index; nullptr without a run or past its end. */
	const FRunLevel* GetRunLevel(int32 Index) const;
	/** Server, run start: the first run level's biome (by the run seed) and level. */
	void StartRun();
	/** Next level parameters per exit (main, then bonus): from the next run level, else GetShuffledOptions. */
	TArray<FLevelParams> GetExitOptions() const;
	void FillRunBuildInfo();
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

	UPROPERTY(ReplicatedUsing = OnRep_BuildInfo)
	FLevelBuildInfo BuildInfo;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> Pieces;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelDoor>> Doors;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelLift>> Lifts;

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

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelShopOffer>> ShopOffers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelExit>> Exits;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelMechanism>> Mechanisms;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AItemsContainer>> KeyContainers;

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

	/** The core tiles of the biome's tile set, in set order (FLevelCorePlacement::Core indexes them). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<const ULevelCoreTile>> Cores;

	TArray<FLevelCorePlacement> CorePlacements;

	TArray<FLevelCell> SpawnTileCells;
	TArray<FLevelCell> RewardTileCells;
	/** By block: world reward points of its core. */
	TMap<int32, TArray<FVector>> CoreRewardPoints;
	/** By cell: the world reward point of its reward tile. */
	TMap<FLevelCell, FVector> TileRewardPoints;
	/** By block: world spawn points of its point tiles and core. */
	TMap<int32, TArray<FTransform>> SpawnPoints;

	/** By block (LevelRoomStyles::Pick): arenas, normal rooms, shops, reward rooms; nullptr for corridors / elevators. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<const ULevelArenaStyle>> RoomStyles;

	/** Walls built as wall niches: arena walls (PuzzleSlots R6), then walls of corridors / normal rooms for their reward
	 *  rooms' puzzles (LevelSideRoomNiches, LevelGenerationRules A7). */
	TArray<FLevelWallNiche> WallNiches;

	/** A wall spot of an arena cell: decor (Tile set) or a free wall. */
	struct FArenaWallSpot
	{
		int32 Block = INDEX_NONE;
		FLevelCell Cell;
		ELevelCellDir Dir = ELevelCellDir::Right;
		const class ULevelTile* Tile = nullptr;
	};
	TArray<FArenaWallSpot> ArenaDecor;
	TArray<FArenaWallSpot> FreeArenaWalls;
	/** Decor in a cell corner between faces Corner and Corner + 1 (LevelGenerationRules B11). */
	struct FCornerDecorSpot
	{
		int32 Block = INDEX_NONE;
		FLevelCell Cell;
		int32 Corner = 0;
		const class ULevelTile* Tile = nullptr;
	};
	TArray<FCornerDecorSpot> CornerDecor;
	/** By layout puzzle: where its triggers stand (PuzzleSlots R7). */
	TArray<TArray<FTransform>> PuzzleTriggerSpots;

	FLevelRoomLayout Layout;
	FLevelRoomGeometry Geometry;
	int32 AppliedBuildNumber = 0;
	int32 RunSeed = 0;
	int32 LevelNumber = 0;
	int32 DifficultyLevel = 1;
	FSimpleMulticastDelegate RunCompleted;
	int32 PendingExit = INDEX_NONE;

	/** An exit stands this far inside its elevator from the wall it covers. */
	static constexpr float ExitInset = 20.f;
	/** A door mechanism stands this share of the tile size from its cell's centre towards the door. */
	static constexpr float MechanismOffsetShare = 0.3f;
	/** Several keys in one cell are spread this far apart. */
	static constexpr float KeySpacing = 120.f;
	/** An arena's own light hangs this high above its floor. */
	static constexpr float ArenaLightHeight = 350.f;
	static constexpr float ArenaLightRadius = 2500.f;
	/** Decor stands this share of the way from its cell's centre to the wall. */
	static constexpr float DecorWallShare = LevelTileEnvelope::DecorWallShare;
	/** A puzzle's lamps hang this high over its reward cell / this far above its door's top. */
	static constexpr float RewardLampHeight = 220.f;
	static constexpr float DoorLampGap = 40.f;
};
