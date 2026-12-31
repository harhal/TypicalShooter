// The plan of a layered level: blocks (rooms and corridors) over cells, connected by doors (LevelRooms R2-R7).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelCell.h"
#include "LevelGen/Rooms/LevelRoomHeight.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "Misc/EnumRange.h"
#include "LevelRoomLayout.generated.h"

/** What a block of the level is for (R5). */
UENUM(BlueprintType)
enum class ELevelRoomKind : uint8
{
	Corridor,
	/** The elevator the level starts in. */
	Entrance,
	/** The elevator of the main exit. */
	MainExit,
	BigArena,
	SmallArena,
	/** A one cell dead end behind a hinted wall of an arena. */
	RewardRoom,
	/** A one cell dead end of an arena: a second exit through a boss fight. */
	BonusElevator,
	/** A dead end off a corridor where junk buys goods (LevelStructures R8); one per level. */
	Shop,
	/** The dead end the main route leads to: the boss fight (BossArena R1, R2); one per level. */
	BossArena,
};

/** How a door behaves (R7). */
UENUM(BlueprintType)
enum class ELevelDoorState : uint8
{
	/** An open doorway. */
	Open,
	/** Closed, opens by itself when someone comes near. */
	Unlocked,
	/** Closed, opened by a mechanism on the player's side. */
	Mechanism,
	/** Shut for good, the other side is visible; not a connection. */
	Broken,
	/** Behaves as Unlocked until its arena is activated, then locked until the fight is over. */
	Arena,
	/** A hinted wall of an arena that opens once the arena is cleared. */
	RewardRoomWall,
};

/** Cover on an arena (LevelStructures R3). */
UENUM(BlueprintType)
enum class ELevelCoverKind : uint8
{
	/** Taller than a pawn. */
	Full,
	/** About a metre: crouch behind, shoot over. */
	Half,
	DestructibleFull,
	DestructibleHalf,
	/** Floor to ceiling, in the middle of its cell. */
	Pillar,
	/** Two walls at 120 degrees from the middle of its cell to its corners Dir - 1 and Dir + 1, open towards corner Dir
	 *  (faces Dir and Dir + 1): cover from two ways at once (TileOccupancy R7, R8). */
	Corner,
};

ENUM_RANGE_BY_FIRST_AND_LAST(ELevelCoverKind, ELevelCoverKind::Full, ELevelCoverKind::Corner);

/** Where AttachBlock may put the door: faces of a layer, also floors / ceilings, or only floors / ceilings (stairs). */
enum class ELevelAttachDirs : uint8
{
	Faces,
	Any,
	Vertical,
};

/** A ramp inside a block (LevelGenerationRules A5): in Cell, rising one layer towards its face Uphill. */
struct FLevelRamp
{
	FLevelCell Cell;
	ELevelCellDir Uphill = ELevelCellDir::Right;
};

/** The core whose shape a block has (ArenaCores R1): where the plan put it. */
struct FLevelBlockCore
{
	/** Its entry in the Core role of the style's tile set; INDEX_NONE: the block was grown. */
	int32 Entry = INDEX_NONE;
	FLevelCell Anchor;
	/** Clockwise 60 degree steps. */
	int32 Steps = 0;
};

struct TYPICALSHOOTER_API FLevelBlock
{
	ELevelRoomKind Kind = ELevelRoomKind::Corridor;
	TArray<FLevelCell> Cells;
	/** Part of the level between two big arenas the block belongs to (0 = from the entrance). */
	int32 Zone = 0;
	/** Arena a reward room / bonus elevator belongs to; INDEX_NONE for other blocks. */
	int32 Owner = INDEX_NONE;
	/** A tall room's cells of the next layer up: its air, no block's cells (LevelStructures R11). */
	TArray<FLevelCell> Air;
	/** Ramps between the block's own layers: a big arena over two layers (LevelGenerationRules A5). */
	TArray<FLevelRamp> Ramps;
	/** Its cells nobody walks through, known from its core's template (ArenaCores R4): no doors on them. */
	TArray<FLevelCell> Blocking;
	FLevelBlockCore Core;
	/** A big arena's entry in FLevelRoomsParams::BigArenaStyles (= the biome's list); INDEX_NONE: none. */
	int32 StyleEntry = INDEX_NONE;
	/** The height its style asks for (BiomeSettings R10a); it may not have fitted. */
	ELevelRoomHeight Height = ELevelRoomHeight::OneLayer;

	bool IsCorridor() const { return Kind == ELevelRoomKind::Corridor; }
	/** Two layers high (LevelStructures R11). */
	bool IsTall() const { return !Air.IsEmpty(); }
	bool IsArena() const { return Kind == ELevelRoomKind::BigArena || Kind == ELevelRoomKind::SmallArena || Kind == ELevelRoomKind::BossArena; }
	/** An elevator shaft: a column of cells over every layer, the door on one of them (LevelGenerationRules A1, A3a). */
	bool IsShaft() const { return Kind == ELevelRoomKind::Entrance || Kind == ELevelRoomKind::MainExit || Kind == ELevelRoomKind::BonusElevator; }
	/** A one door room attached to its arena (may touch a room). */
	bool IsArenaDeadEnd() const { return Kind == ELevelRoomKind::RewardRoom || Kind == ELevelRoomKind::BonusElevator; }
};

/** A door on one face (or floor / ceiling) between two blocks; Cell belongs to BlockA, its neighbour in Dir to BlockB. */
struct TYPICALSHOOTER_API FLevelDoor
{
	FLevelCell Cell;
	ELevelCellDir Dir = ELevelCellDir::Right;
	int32 BlockA = INDEX_NONE;
	int32 BlockB = INDEX_NONE;
	ELevelDoorState State = ELevelDoorState::Open;
	/** Effort of shooting it through if it is a reward room's wall without a puzzle (ALevelDoor::DestructibleEffort). */
	int32 DestructibleEffort = 1;
	/** A way between zones around a big arena: a branch of the main route (TileStates R26). */
	bool bBypass = false;
	/** A door of the main route that a mechanism behind it powers from the start (TileStates R27, R30a). */
	bool bHeldOpen = false;

	FLevelCell GetOtherCell() const { return LevelCells::GetNeighbor(Cell, Dir); }
	bool IsConnection() const { return State != ELevelDoorState::Broken; }
	bool Joins(const int32 Block) const { return BlockA == Block || BlockB == Block; }
	int32 GetOtherBlock(const int32 Block) const { return BlockA == Block ? BlockB : BlockA; }
};

/** What an arena's reward spot is (R10, R11). */
enum class ELevelRewardKind : uint8
{
	/** Every arena's own reward. */
	Base,
	/** The upgraded reward bonus. */
	Upgraded,
	/** Inside a reward room. */
	RewardRoom,
	/** The special reward of the boss arena, given out with the key card (BossArena R7). */
	Boss,
};

/** A reward container: Base appears once its arena is beaten, the others once their puzzle is solved (ArenaPuzzles R9). */
struct TYPICALSHOOTER_API FLevelRewardSpot
{
	FLevelCell Cell;
	/** The block it belongs to: an arena, or the corridor / normal room a side reward room opens from (LevelGenerationRules A6). */
	int32 Block = INDEX_NONE;
	ELevelRewardKind Kind = ELevelRewardKind::Base;
	/** Rarity rank of the reward (0 = the most common). */
	int32 Quality = 0;
};

/** A bonus elevator of an arena (R11): one more exit (BossArena R14). */
struct TYPICALSHOOTER_API FLevelBonusElevator
{
	int32 Block = INDEX_NONE;
	int32 Arena = INDEX_NONE;
};

/** The puzzle opening an above-base reward of a block (ArenaPuzzles R3, R9; LevelGenerationRules A7). */
struct TYPICALSHOOTER_API FLevelArenaPuzzle
{
	/** The block whose reward it opens and whose slots / cells hold its triggers: an arena, a corridor or a normal room. */
	int32 Block = INDEX_NONE;
	/** What it opens: index into FLevelRoomLayout::Rewards, INDEX_NONE if it is a bypass or a mechanism's power. */
	int32 Reward = INDEX_NONE;
	/** The bypass door it opens, INDEX_NONE if none (TileStates R27). */
	int32 Door = INDEX_NONE;
	/** Spec.TriggerCount triggers as rolled; the builder places them into tile slots of the arena (PuzzleSlots R7). */
	FArenaPuzzleSpec Spec;
};

/** A mechanism (R12): powers a door or is a puzzle's trigger; the player brings its resource (BiomeSettings R15). */
struct TYPICALSHOOTER_API FLevelMechanismSpot
{
	FLevelCell Cell;
	/** The door it stands at, on Cell's side, and powers. INDEX_NONE for a puzzle's trigger. */
	int32 Door = INDEX_NONE;
	/** The PowerMechanisms puzzle it is a trigger of, INDEX_NONE if none. */
	int32 Puzzle = INDEX_NONE;
	/** The element is inside from the start; else the player brings one (TileStates R28). */
	bool bHolds = false;
	/** The puzzle that powers the mechanism itself (TileStates R29), INDEX_NONE if it needs none. */
	int32 PoweredBy = INDEX_NONE;
	/** Effort of bringing its resource (ULevelStateComponent::Effort), read from the picked prefab by the builder. */
	int32 Effort = 0;
};

/** A railing face (LevelStructures R12): face Dir of Cell (a room / corridor cell of an upper layer) opens on the air of
 * tall room Room; one can look and jump down. */
struct FLevelOverlook
{
	FLevelCell Cell;
	ELevelCellDir Dir = ELevelCellDir::Right;
	int32 Room = INDEX_NONE;
};

/** A cover piece inside Cell (TileOccupancy R8): a slab through its middle from corner Dir to corner Dir + 3 (Dir 0 .. 2),
 * a pillar in its middle (Dir then means nothing) or a corner open towards corner Dir. One tile per cell (R3). */
struct TYPICALSHOOTER_API FLevelCoverSpot
{
	FLevelCell Cell;
	ELevelCellDir Dir = ELevelCellDir::Right;
	ELevelCoverKind Kind = ELevelCoverKind::Full;

	bool IsPillar() const { return Kind == ELevelCoverKind::Pillar; }
	bool IsCorner() const { return Kind == ELevelCoverKind::Corner; }
	bool operator==(const FLevelCoverSpot& Other) const
	{
		return Cell == Other.Cell && Kind == Other.Kind && (IsPillar() || Dir == Other.Dir);
	}
};

struct TYPICALSHOOTER_API FLevelRoomLayout
{
	int32 Seed = 0;
	FLevelCellSpace Space;
	/** How its corridors grow (FLevelRoomsParams::CorridorStraightChance). */
	float CorridorStraightChance = 0.f;
	/** Block id = index. */
	TArray<FLevelBlock> Blocks;
	TArray<FLevelDoor> Doors;
	int32 Entrance = INDEX_NONE;
	int32 MainExit = INDEX_NONE;
	/** The arena at the end of the main route (BossArena R1). */
	int32 BossArena = INDEX_NONE;
	/** Big arenas from the entrance to the boss arena. */
	TArray<int32> BigArenas;
	/** Blocks of the main route in walking order (LevelRooms::FindMainRoute). */
	TArray<int32> MainRoute;
	TArray<FLevelMechanismSpot> Mechanisms;
	TArray<FLevelRewardSpot> Rewards;
	TArray<FLevelBonusElevator> BonusElevators;
	TArray<FLevelArenaPuzzle> Puzzles;
	/** Cover on the arenas (LevelStructures R4). */
	TArray<FLevelCoverSpot> Covers;
	/** Railing faces over tall rooms (LevelStructures R12). */
	TArray<FLevelOverlook> Overlooks;
	/** Cells whose floor is a grate (LevelStructures R13). */
	TArray<FLevelCell> Grates;

	bool IsGrate(const FLevelCell& Cell) const { return Grates.Contains(Cell); }

	/** Inside the space and taken by neither a block nor a tall room's air. */
	bool IsFree(const FLevelCell& Cell) const { return Space.Contains(Cell) && !CellBlocks.Contains(Cell) && !AirBlocks.Contains(Cell); }
	/** Block that owns Cell, INDEX_NONE if none. */
	int32 GetBlockAt(const FLevelCell& Cell) const;
	/** Tall room whose air Cell is, INDEX_NONE if none. */
	int32 GetAirBlockAt(const FLevelCell& Cell) const;
	/** Makes Block tall: the free cells above its cells become its air. */
	void AddAir(int32 Block, const TArray<FLevelCell>& Cells);

	/** Adds free cells to Block (a two layer arena's terrace). */
	void AddCells(int32 Block, const TArray<FLevelCell>& Cells);
	/** Cell is the lower cell of a block's inner ramp (no doors there). */
	bool IsRampCell(const FLevelCell& Cell) const;
	/** Nobody walks through Cell: a blocking cell of its block's core (ArenaCores R4). */
	bool IsBlockingCell(const FLevelCell& Cell) const;

	/** Adds a block over free cells; returns its id. */
	int32 AddBlock(ELevelRoomKind Kind, const TArray<FLevelCell>& Cells, int32 Zone);
	/** Removes the last added block and its doors (undo of a failed attachment). */
	void RemoveLastBlock();
	/** Removes blocks (and their doors), renumbering the rest. */
	void RemoveBlocks(const TArray<int32>& BlockIds);

	/** A cell of stairs: one end of a door up / down. Stair cells have no doors on their faces. */
	bool IsStairCell(const FLevelCell& Cell) const;
	/** Some door starts or ends at Cell. */
	bool HasDoorAt(const FLevelCell& Cell) const;
	/** The cell of Block where its elevator cab stops: the cell of its first door, else its first cell. */
	FLevelCell GetElevatorCell(int32 Block) const;
	/** Faces of Cell towards cells of the same block. */
	TArray<ELevelCellDir> GetInnerFaces(const FLevelCell& Cell) const;

	/** Index of a door between two blocks (connecting doors first); INDEX_NONE if none. */
	int32 FindDoor(int32 BlockA, int32 BlockB) const;
	TArray<int32> GetDoorsOf(int32 Block) const;
	/** Blocks behind the connecting doors of Block. */
	TArray<int32> GetLinkedBlocks(int32 Block) const;

private:
	TMap<FLevelCell, int32> CellBlocks;
	TMap<FLevelCell, int32> AirBlocks;
};

namespace LevelRooms
{
	/**
	 * Whether a door may join A and B through Dir (R4): a corridor joins anything; a room joins a room only if one of them
	 * is a reward room / bonus elevator; through floors and ceilings only corridors (stairs).
	 */
	TYPICALSHOOTER_API bool CanConnect(const FLevelBlock& A, const FLevelBlock& B, ELevelCellDir Dir);

	/**
	 * Adds a door from Cell through Dir: both cells in different blocks, CanConnect, at most one connecting door per pair,
	 * a broken door only between blocks with no door, no door on a face of a stair cell or of a cell that blocks the way. Returns the door index or INDEX_NONE.
	 */
	TYPICALSHOOTER_API int32 AddDoor(FLevelRoomLayout& Layout, const FLevelCell& Cell, ELevelCellDir Dir, ELevelDoorState State);

	/**
	 * Grows a new block of Kind from a free cell next to Anchor and joins them with a door. Door spots are tried in random
	 * order; a spot works if the shape reaches MinSize (corridors: chains, big arenas: fat core) and the door is allowed.
	 * Dirs limits the door spots to faces, floors / ceilings or both. Stairs (R13) start only at a corridor cell with no
	 * doors and at most one corridor neighbour, and the new corridor's second cell lies opposite that neighbour, so the
	 * ramp in the lower cell leads from the lower corridor straight into the upper one. Faces of stair cells take no doors.
	 * OnlyFace / OnlyLayer limit the door to that face / to Anchor's cells of that layer. Returns the new block id or INDEX_NONE.
	 */
	TYPICALSHOOTER_API int32 AttachBlock(FLevelRoomLayout& Layout, int32 Anchor, ELevelRoomKind Kind, int32 MinSize, int32 TargetSize,
		int32 Zone, ELevelDoorState State, ELevelAttachDirs Dirs, FRandomStream& Random, int32 OnlyFace = INDEX_NONE, int32 OnlyLayer = INDEX_NONE);
}
