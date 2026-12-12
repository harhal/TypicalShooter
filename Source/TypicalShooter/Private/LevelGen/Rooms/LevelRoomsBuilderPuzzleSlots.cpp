// ALevelRoomsBuilder: where the arena puzzles' triggers stand (PuzzleSlots R7, R8) — in the trigger slots of the arena's
// decor, pillars and wall niches, decor swapped for decor with slots when short, else at the arena's free walls. Planned on
// every machine (the swaps change the decor), the triggers spawned on the server.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/Puzzles/PuzzleSlotPlan.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTiles.h"

namespace LevelRoomsBuilderPuzzleSlots
{
	TArray<FLevelTileTriggerSlot> GetSlots(const TSoftClassPtr<AActor>& Prefab)
	{
		return LevelTriggerSlots::Collect(Prefab.LoadSynchronous());
	}

	/** Decor tiles of the set the arena's decor comes from (the style's if it has a fitting one, else the biome's) that carry
	 * slots, as swap options; Tiles gets the matching tile per option. */
	TArray<FPuzzleSlotDecorOption> GetDecorOptions(const FLevelRoomsBiome& Rooms, const ULevelArenaStyle& Style, const ELevelRoomKind Kind,
		TArray<const ULevelTile*>& Tiles)
	{
		FLevelTileQuery Query;
		Query.Role = ELevelTileRole::Decor;
		Query.RoomKind = Kind;
		auto Fits = [&Query](const ULevelTile* Tile) { return Tile && Tile->Weight > 0.f && !Tile->Prefab.IsNull() && LevelTiles::Matches(*Tile, Query); };
		const ULevelTileSet* Set = Style.TileSet && Style.TileSet->Tiles.ContainsByPredicate(Fits) ? Style.TileSet.Get() : Rooms.TileSet.Get();
		TArray<FPuzzleSlotDecorOption> Options;
		for (const ULevelTile* Tile : Set ? Set->Tiles : TArray<TObjectPtr<const ULevelTile>>())
		{
			TArray<FLevelTileTriggerSlot> Slots = Fits(Tile) ? GetSlots(Tile->Prefab) : TArray<FLevelTileTriggerSlot>();
			if (!Slots.IsEmpty())
			{
				Options.Add({MoveTemp(Slots), Tile->Weight});
				Tiles.Add(Tile);
			}
		}
		return Options;
	}

	/** Cells a trigger at the walls could hide in: a pillar, a reward, a mechanism or a door stands there. */
	TSet<FLevelCell> GetBusyCells(const FLevelRoomLayout& Layout)
	{
		TSet<FLevelCell> Cells;
		for (const FLevelCoverSpot& Spot : Layout.Covers)
		{
			if (Spot.IsPillar())
			{
				Cells.Append(LevelRooms::GetCoverCells(Spot));
			}
		}
		for (const FLevelRewardSpot& Reward : Layout.Rewards)
		{
			Cells.Add(Reward.Cell);
		}
		for (const FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
		{
			Cells.Add(Mechanism.Cell);
		}
		for (const FLevelDoor& Door : Layout.Doors)
		{
			Cells.Add(Door.Cell);
			Cells.Add(Door.GetOtherCell());
		}
		return Cells;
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

	/** Every trigger kind: a free wall takes any. */
	FLevelTileTriggerSlot MakeWallSlot()
	{
		int32 Kinds = 0;
		for (const EArenaTriggerKind Kind : {EArenaTriggerKind::Target, EArenaTriggerKind::Destructible, EArenaTriggerKind::Button})
		{
			Kinds |= 1 << static_cast<int32>(Kind);
		}
		return {FTransform::Identity, Kinds};
	}
}

void ALevelRoomsBuilder::PlanPuzzleSlots(const TArray<FLevelRoomPiece>& Built, const FLevelPieceSpawner& Spawner)
{
	using namespace LevelRoomsBuilderPuzzleSlots;
	PuzzleTriggerSpots.Reset();
	PuzzleTriggerSpots.SetNum(Layout.Puzzles.Num());
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomPuzzleSlots")))));
	const TSet<FLevelCell> BusyCells = GetBusyCells(Layout);
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		TArray<int32> ArenaPuzzles;
		TArray<FPuzzleSlotNeed> Needs;
		for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
		{
			const FLevelArenaPuzzle& Puzzle = Layout.Puzzles[Index];
			const EArenaTriggerKind Kind = ArenaPuzzles::GetTriggerKind(Puzzle.Spec.Kind);
			if (Puzzle.Arena == Block && Kind != EArenaTriggerKind::Mechanism)
			{
				ArenaPuzzles.Add(Index);
				Needs.Add({Kind, Puzzle.Spec.TriggerCount});
			}
		}
		if (Needs.IsEmpty())
		{
			continue;
		}

		// Slots of the arena's decor, pillars and wall niches (decor swapped when short), then its free walls; quiet cells
		// before busy ones each time.
		TArray<FPuzzleSlotNeed> Rest = Needs;
		const ULevelArenaStyle* Style = ArenaStyles.IsValidIndex(Block) ? ArenaStyles[Block].Get() : nullptr;
		TArray<const ULevelTile*> OptionTiles;
		const TArray<FPuzzleSlotDecorOption> Options = Style ? GetDecorOptions(Biome->Rooms, *Style, Layout.Blocks[Block].Kind, OptionTiles)
			: TArray<FPuzzleSlotDecorOption>();
		for (const bool bBusy : {false, true})
		{
			TArray<FPuzzleSlotCarrier> Carriers;
			TArray<int32> DecorOf;
			for (int32 Index = 0; Index < ArenaDecor.Num(); ++Index)
			{
				if (ArenaDecor[Index].Block == Block && BusyCells.Contains(ArenaDecor[Index].Cell) == bBusy)
				{
					Carriers.Add({GetWallSpotTransform(ArenaDecor[Index].Cell, ArenaDecor[Index].Dir), GetSlots(ArenaDecor[Index].Tile->Prefab),
						ArenaDecor[Index].Cell, true});
					DecorOf.Add(Index);
				}
			}
			for (int32 Index = 0; Index < Layout.Covers.Num(); ++Index)
			{
				const FLevelCoverSpot& Cover = Layout.Covers[Index];
				if (Cover.IsPillar() && Layout.GetBlockAt(Cover.Cell) == Block && BusyCells.Contains(Cover.Cell) == bBusy)
				{
					Carriers.Add({GetCoverTransform(Index), LevelTriggerSlots::Collect(GetCoverClass(Index)), Cover.Cell, false});
				}
			}
			for (const FLevelWallNiche& Niche : WallNiches)
			{
				const ULevelTile* Tile = Niche.Block == Block && BusyCells.Contains(Niche.Cell) == bBusy
					? Spawner.PickWallNicheTile(Built[Niche.Piece], Niche, LevelTiles::MakePieceSeed(Layout.Seed, Niche.Piece)) : nullptr;
				if (Tile)
				{
					Carriers.Add({Geometry.GetFaceTransform(Niche.Cell, Niche.Dir), GetSlots(Tile->Prefab), Niche.Cell, false});
				}
			}
			const FPuzzleSlotPlan Plan = PuzzleSlotPlanner::Plan(Carriers, Options, Rest, Random);
			for (const TPair<int32, int32>& Swap : Plan.Swapped)
			{
				ArenaDecor[DecorOf[Swap.Key]].Tile = OptionTiles[Swap.Value];
			}
			Take(Plan, ArenaPuzzles, Rest, PuzzleTriggerSpots);
		}
		for (const bool bBusy : {false, true})
		{
			TArray<FPuzzleSlotCarrier> Walls;
			for (const FArenaWallSpot& Wall : FreeArenaWalls)
			{
				if (Wall.Block == Block && BusyCells.Contains(Wall.Cell) == bBusy)
				{
					Walls.Add({GetWallSpotTransform(Wall.Cell, Wall.Dir), {MakeWallSlot()}, Wall.Cell, false});
				}
			}
			Take(PuzzleSlotPlanner::Plan(Walls, {}, Rest, Random), ArenaPuzzles, Rest, PuzzleTriggerSpots);
		}
	}
}
