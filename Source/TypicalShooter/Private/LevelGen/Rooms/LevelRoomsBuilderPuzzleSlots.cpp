// ALevelRoomsBuilder: where the arena puzzles' triggers stand (PuzzleSlots R7, R8) — in the trigger slots of the arena's
// decor, pillars and wall niches, decor swapped for decor with slots when short; the puzzles are fitted to those slots first
// (LevelGenerationRules B8: kind, count). Planned on every machine (the swaps change the decor), the triggers spawned on the server.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCoreSlots.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleFit.h"
#include "LevelGen/Rooms/Puzzles/PuzzleSlotPlan.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelRoomsBuilderPuzzleSlots
{
	TArray<FLevelTileSlot> GetSlots(const TSoftClassPtr<AActor>& Prefab)
	{
		return LevelSlots::Collect(Prefab.LoadSynchronous());
	}

	/** How little a cell may hide a trigger at its walls: quiet, by a door, something stands in it (a pillar, a reward, a
	 *  mechanism). */
	enum ECellTier : int32 { Quiet, ByDoor, Occupied, TierCount };

	/** The tiers of the cells that are not quiet. */
	TMap<FLevelCell, int32> GetCellTiers(const FLevelRoomLayout& Layout)
	{
		TMap<FLevelCell, int32> Tiers;
		auto Raise = [&Tiers](const FLevelCell& Cell, const int32 Tier)
		{
			int32& Current = Tiers.FindOrAdd(Cell);
			Current = FMath::Max(Current, Tier);
		};
		for (const FLevelDoor& Door : Layout.Doors)
		{
			Raise(Door.Cell, ByDoor);
			Raise(Door.GetOtherCell(), ByDoor);
		}
		for (const FLevelCoverSpot& Spot : Layout.Covers)
		{
			for (const FLevelCell& Cell : Spot.IsPillar() ? LevelRooms::GetCoverCells(Spot) : TArray<FLevelCell>())
			{
				Raise(Cell, Occupied);
			}
		}
		for (const FLevelRewardSpot& Reward : Layout.Rewards)
		{
			Raise(Reward.Cell, Occupied);
		}
		for (const FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
		{
			if (Mechanism.Door != INDEX_NONE)
			{
				Raise(Mechanism.Cell, Occupied);
			}
		}
		return Tiers;
	}

	/** Adds the picks of Plan to Spots and takes them off Rest. */
	void Take(const FPuzzleSlotPlan& Plan, const TArray<int32>& Puzzles, TArray<FPuzzleSlotNeed>& Rest, TArray<TArray<FTransform>>& Spots)
	{
		for (int32 Need = 0; Need < Rest.Num(); ++Need)
		{
			Rest[Need].Count -= Plan.Triggers[Need].Num();
			for (const FPuzzleSlotPick& Pick : Plan.Triggers[Need])
			{
				Spots[Puzzles[Need]].Add(Pick.Transform);
			}
		}
	}
}

void ALevelRoomsBuilder::PlanPuzzleSlots(const TArray<FLevelRoomPiece>& Built, const FLevelPieceSpawner& Spawner)
{
	using namespace LevelRoomsBuilderPuzzleSlots;
	PuzzleTriggerSpots.Reset();
	PuzzleTriggerSpots.SetNum(Layout.Puzzles.Num());
	FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomPuzzleSlots);
	const TMap<FLevelCell, int32> CellTiers = GetCellTiers(Layout);
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		TArray<int32> ArenaPuzzles;
		TArray<FArenaPuzzleSpec> Specs;
		for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
		{
			const FLevelArenaPuzzle& Puzzle = Layout.Puzzles[Index];
			if (Puzzle.Block == Block && !ArenaPuzzles::HasNoTriggers(Puzzle.Spec))
			{
				ArenaPuzzles.Add(Index);
				Specs.Add(Puzzle.Spec);
			}
		}
		if (Specs.IsEmpty())
		{
			continue;
		}
		const TArray<FPuzzleSlotDecorOption> Options;

		// The block's slots known, its puzzles fit them (B8): kind, count; no slots at all, no triggers.
		Specs = ArenaPuzzleFit::Fit(Specs, GatherSlotCarriers(Block, -1, CellTiers, Built, Spawner), Options,
			Rooms.Puzzles.TimePerTrigger, Random);
		TArray<FPuzzleSlotNeed> Rest;
		for (int32 Index = 0; Index < Specs.Num(); ++Index)
		{
			Layout.Puzzles[ArenaPuzzles[Index]].Spec = Specs[Index];
			Rest.Add({ArenaPuzzles::GetTriggerKind(Specs[Index].Kind), Specs[Index].TriggerCount});
		}

		// The slots of the decor, pillars and wall niches (decor swapped when short); quiet cells first, cells where
		// something stands last.
		for (int32 Tier = Quiet; Tier < TierCount; ++Tier)
		{
			PlanSlotPass(Block, Tier, CellTiers, Built, Spawner, Options, ArenaPuzzles, Rest, Random);
		}
	}
}

TArray<FPuzzleSlotCarrier> ALevelRoomsBuilder::GatherSlotCarriers(const int32 Block, const int32 Tier, const TMap<FLevelCell, int32>& CellTiers,
	const TArray<FLevelRoomPiece>& Built, const FLevelPieceSpawner& Spawner) const
{
	using namespace LevelRoomsBuilderPuzzleSlots;
	auto InTier = [&CellTiers, Tier](const FLevelCell& Cell) { return Tier < 0 || CellTiers.FindRef(Cell) == Tier; };
	TArray<FPuzzleSlotCarrier> Carriers;
	for (int32 Index = 0; Index < Built.Num(); ++Index)
	{
		const FLevelRoomPiece& Piece = Built[Index];
		const int32 PieceBlock = Layout.GetBlockAt(Piece.Cell);
		// Over stairs a chamfer is two layers high or has no floor before it: nothing stands in its slots.
		const bool bOnStairs = Piece.Kind == ELevelRoomPieceKind::Chamfer && Layout.IsStairCell(Piece.Cell);
		// Nobody gets to the walls behind a station or a structure.
		const bool bBehind = Occupancy.GetRole(Piece.Cell) == ELevelTileRole::Structure;
		// A door's slots are for its own mechanism.
		if (PieceBlock != Block || bOnStairs || bBehind || Piece.Kind == ELevelRoomPieceKind::Door || !InTier(Piece.Cell))
		{
			continue;
		}
		const TSoftClassPtr<AActor> Prefab = LevelRoomPiecePrefabs::GetPrefab(Spawner.GetPieceTileSet(Piece), Piece,
			LevelTiles::MakePieceSeed(Layout.Seed, Index));
		const TArray<FLevelTileSlot> Slots = GetSlots(Prefab);
		if (!Slots.IsEmpty())
		{
			Carriers.Add({FLevelPieceSpawner::GetPieceTransform(Geometry, Piece), Slots, Piece.Cell, false});
		}
	}
	for (int32 Index = 0; Index < Layout.Covers.Num(); ++Index)
	{
		const FLevelCoverSpot& Cover = Layout.Covers[Index];
		if (Cover.IsPillar() && Layout.GetBlockAt(Cover.Cell) == Block && InTier(Cover.Cell))
		{
			Carriers.Add({GetCoverTransform(Index), LevelSlots::Collect(GetCoverClass(Index)), Cover.Cell, false});
		}
	}
	// The room's core (LevelGenerationRules B8), its slots on their own cells (CoreEditor R3a).
	for (const FLevelCorePlacement& Placement : CorePlacements)
	{
		if (Placement.Block != Block)
		{
			continue;
		}
		const TArray<FLevelTileSlot> Slots = LevelSlots::Collect(Cores[Placement.Core]->GetClass());
		for (const FLevelCoreSlotCell& Group : LevelCoreSlots::GroupByCell(Slots, Placement.Anchor, Placement.Rotation, Geometry))
		{
			if (InTier(Group.Cell))
			{
				Carriers.Add({GetCoreTransform(Placement), Group.Slots, Group.Cell, false});
			}
		}
	}
	return Carriers;
}

void ALevelRoomsBuilder::PlanSlotPass(const int32 Block, const int32 Tier, const TMap<FLevelCell, int32>& CellTiers, const TArray<FLevelRoomPiece>& Built,
	const FLevelPieceSpawner& Spawner, const TArray<FPuzzleSlotDecorOption>& Options, const TArray<int32>& PuzzleIndices,
	TArray<FPuzzleSlotNeed>& Rest, FRandomStream& Random)
{
	using namespace LevelRoomsBuilderPuzzleSlots;
	TArray<int32> DecorOf;
	const TArray<FPuzzleSlotCarrier> Carriers = GatherSlotCarriers(Block, Tier, CellTiers, Built, Spawner);
	const FPuzzleSlotPlan Plan = PuzzleSlotPlanner::Plan(Carriers, Options, Rest, Random);
	Take(Plan, PuzzleIndices, Rest, PuzzleTriggerSpots);
}
