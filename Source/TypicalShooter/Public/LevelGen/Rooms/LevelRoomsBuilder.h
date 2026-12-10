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
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelRoomsBuilder.generated.h"

class AItemsContainer;
class ALevelArena;
class ALevelBonusElevator;
class ALevelDoor;
class ALevelLift;
class ALevelCover;
class ALevelShopOffer;
class ALevelExit;
class ALevelMechanism;
class AArenaPuzzle;
class AArenaPuzzleTrigger;
class ULevelArenaStyle;
class ULevelBiome;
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
	/** Server: by the layout's bonus elevators. */
	const TArray<TObjectPtr<ALevelBonusElevator>>& GetBonusElevators() const { return BonusElevators; }
	/** Server: the main exit first, then the bonus elevators' exits. */
	const TArray<TObjectPtr<ALevelExit>>& GetExits() const { return Exits; }
	/** Server: a puzzle per layout puzzle, by index (ArenaPuzzles). */
	const TArray<TObjectPtr<AArenaPuzzle>>& GetPuzzles() const { return Puzzles; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** The biome's niche settings in cell units (hex circumradius 1) (R1a, D6). */
	static struct FLevelCorridorDecorRoll MakeCorridorDecorRoll(const struct FLevelRoomsBiome& Set, double Circumradius);
	/** Where a slot's niche stands: the middle of its gap on the floor, +X into the corridor, not scaled. */
	static FTransform GetNicheTransform(const FLevelRoomGeometry& Geometry, const struct FLevelRoomPiece& Piece,
		const struct FLevelCorridorDecorSlot& Slot);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void BuildPieces(const FLevelRoomLayout& Built);
	AActor* SpawnPiece(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform);
	/** A style per block (nullptr off arenas) by the level seed, on clients too: the pieces' look depends on it (Run R12, R16). */
	void PickArenaStyles();
	/** The style of the arena the piece belongs to; a wall or doorway takes the arena on either side. */
	const ULevelArenaStyle* GetPieceArenaStyle(const struct FLevelRoomPiece& Piece) const;
	/** The biome's theme, blended with the arena style's on arena pieces (Run R15, R16). */
	FLevelVisualTheme GetPieceTheme(const struct FLevelRoomPiece& Piece) const;
	/** Replaces the piece's materials by the theme's, hands its colours to dynamic instances of them. */
	static void ApplyTheme(AActor& Actor, ELevelRoomPieceKind Kind, const FLevelVisualTheme& Theme);
	/** Hands the theme's colours to dynamic instances of the actor's own materials (decor). */
	static void ApplyColors(AActor& Actor, const FLevelVisualTheme& Theme);
	/** The biome's tint on the world's directional lights; a light in every arena whose style has a tint (Run R17). */
	void ApplyLights();
	/** Every arena style's decor along its arena's walls, by the level seed, as pieces (Run R14). */
	void SpawnArenaDecor(const TArray<struct FLevelRoomPiece>& Built);
	FTransform GetPieceTransform(const struct FLevelRoomPiece& Piece) const;
	/** Chamfer pieces that get a niche with wall decor (LevelStructures R1a), by piece index. */
	TMap<int32, struct FLevelCorridorDecorSlot> PickCorridorDecor(const TArray<struct FLevelRoomPiece>& Built) const;
	/** A chamfer split around the slot's niche; the niche takes the theme's colours. PieceSeed picks their tiles. */
	void SpawnChamferWithNiche(const struct FLevelRoomPiece& Piece, const struct FLevelCorridorDecorSlot& Slot, int32 PieceSeed);
	void SetUpDoors();
	/** Server: a lift in every lift shaft (LevelStructures R2a). */
	void SetUpLifts();
	/** Server: cover on the arenas (LevelStructures R4). */
	void SetUpCover();
	/** Server: the shop's offers (LevelStructures R9). */
	void SetUpShop();
	/** Mechanisms on their spots, their keys in containers in the key blocks (R12, R17); a door mechanism unseals its door. */
	void SetUpMechanisms();
	ALevelMechanism* SpawnMechanism(const struct FLevelMechanismSpot& Spot);
	AItemsContainer* SpawnKeyContainer(const FLevelMechanismSpot& Spot, const ALevelMechanism& Mechanism, int32 KeysInBlock);
	void OnMechanismChanged(ALevelMechanism* Mechanism);
	/** An arena on every arena block: waves from the biome's pool (by the level seed), its doors, rewards, secret walls (R9, R10). */
	void SetUpArenas();
	ALevelArena* SpawnArena(int32 Block, FRandomStream& Random, FRandomStream& StyleRandom);
	/** A style of the biome for the arena's kind and the waves rolled from it at the enemy level; none = keep the pool's. */
	void ApplyArenaStyle(ALevelArena& Arena, int32 Block, FRandomStream& Random) const;
	/** A bonus elevator on every bonus elevator spot: its mechanisms, door, exit (closed), boss, reward (R11). */
	void SetUpBonusElevator(const struct FLevelBonusElevator& Spot, ALevelExit* Exit, FRandomStream& Random);
	/** The arena actor of an arena block; nullptr if none. */
	ALevelArena* FindArena(int32 Block) const;
	/** A puzzle per layout puzzle: its triggers on their wall slots, its mechanisms, follow-up, lamps; solving it opens its
	 * reward (ArenaPuzzles R9). */
	void SetUpPuzzles();
	AArenaPuzzle* SpawnPuzzle(int32 Index);
	AArenaPuzzleTrigger* SpawnTrigger(EArenaTriggerKind Kind, const struct FLevelTriggerSlot& Slot);
	/** Where a puzzle's lamp row hangs: over its reward cell, its secret wall or its elevator door. */
	FTransform GetLampTransform(const struct FLevelArenaPuzzle& Puzzle) const;
	TArray<FEnemyWave> MakeFollowUpWaves(EArenaPuzzleFollowUp FollowUp, const ALevelArena* Arena) const;
	void OnPuzzleSolved(int32 Index);
	/** A trigger slot on the wall: where decor would stand (DecorWallShare), facing the wall. */
	FTransform GetWallSpotTransform(const FLevelCell& Cell, ELevelCellDir Dir) const;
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

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelBonusElevator>> BonusElevators;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AArenaPuzzle>> Puzzles;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AArenaPuzzleTrigger>> PuzzleTriggers;

	/** By block, nullptr off arenas. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<const ULevelArenaStyle>> ArenaStyles;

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
	static constexpr float DecorWallShare = 0.7f;
	/** A puzzle's lamps hang this high over its reward cell / this far above its door's top. */
	static constexpr float RewardLampHeight = 220.f;
	static constexpr float DoorLampGap = 40.f;
};
