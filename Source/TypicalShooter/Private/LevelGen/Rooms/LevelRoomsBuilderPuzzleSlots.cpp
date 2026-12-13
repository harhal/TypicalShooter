// ALevelRoomsBuilder: where the arena puzzles' triggers stand (PuzzleSlots R7, R8) — in the trigger slots of the arena's
// decor, pillars and wall niches, decor swapped for decor with slots when short, else at the arena's free walls. Planned on
// every machine (the swaps change the decor), the triggers spawned on the server.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"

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
		const ULevelTileSet* StyleSet = LevelRoomStyles::GetTileSet(Rooms, &Style);
		const ULevelTileSet* Set = StyleSet && StyleSet->Tiles.ContainsByPredicate(Fits) ? StyleSet : Rooms.TileSet.Get();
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

	/** How much a cell may hide a trigger at its walls: 0 quiet, 1 by a door, 2 something stands in it (a pillar, a reward,
	 * a mechanism). */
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
			Raise(Door.Cell, 1);
			Raise(Door.GetOtherCell(), 1);
		}
		for (const FLevelCoverSpot& Spot : Layout.Covers)
		{
			for (const FLevelCell& Cell : Spot.IsPillar() ? LevelRooms::GetCoverCells(Spot) : TArray<FLevelCell>())
			{
				Raise(Cell, 2);
			}
		}
		for (const FLevelRewardSpot& Reward : Layout.Rewards)
		{
			Raise(Reward.Cell, 2);
		}
		for (const FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
		{
			Raise(Mechanism.Cell, 2);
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
	const TMap<FLevelCell, int32> CellTiers = GetCellTiers(Layout);
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		TArray<int32> ArenaPuzzles;
		TArray<FPuzzleSlotNeed> Needs;
		for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
		{
			const FLevelArenaPuzzle& Puzzle = Layout.Puzzles[Index];
			const EArenaTriggerKind Kind = ArenaPuzzles::GetTriggerKind(Puzzle.Spec.Kind);
			if (Puzzle.Block == Block && Kind != EArenaTriggerKind::Mechanism)
			{
				ArenaPuzzles.Add(Index);
				Needs.Add({Kind, Puzzle.Spec.TriggerCount});
			}
		}
		if (Needs.IsEmpty())
		{
			continue;
		}

		// Slots of the arena's decor, pillars and wall niches (decor swapped when short), then its free walls, then the walls
		// of decor without a taken slot (the decor gives way); quiet cells first each time, cells where something stands last.
		TArray<FPuzzleSlotNeed> Rest = Needs;
		const ULevelArenaStyle* Style = RoomStyles.IsValidIndex(Block) ? RoomStyles[Block].Get() : nullptr;
		TArray<const ULevelTile*> OptionTiles;
		const TArray<FPuzzleSlotDecorOption> Options = Style ? GetDecorOptions(Biome->Rooms, *Style, Layout.Blocks[Block].Kind, OptionTiles)
			: TArray<FPuzzleSlotDecorOption>();
		TSet<int32> TakenDecor;
		for (int32 Tier = 0; Tier <= 2; ++Tier)
		{
			PlanSlotPass(Block, Tier, CellTiers, Built, Spawner, Options, OptionTiles, ArenaPuzzles, Rest, TakenDecor, Random);
		}
		for (int32 Tier = 0; Tier <= 2; ++Tier)
		{
			PlanWallPass(Block, Tier, false, CellTiers, ArenaPuzzles, Rest, TakenDecor, Random);
			PlanWallPass(Block, Tier, true, CellTiers, ArenaPuzzles, Rest, TakenDecor, Random);
		}
	}
}

TArray<FPuzzleSlotCarrier> ALevelRoomsBuilder::GatherSlotCarriers(const int32 Block, const int32 Tier, const TMap<FLevelCell, int32>& CellTiers,
	const TArray<FLevelRoomPiece>& Built, const FLevelPieceSpawner& Spawner, TArray<int32>& DecorOf) const
{
	using namespace LevelRoomsBuilderPuzzleSlots;
	auto InTier = [&CellTiers, Tier](const FLevelCell& Cell) { return Tier < 0 || CellTiers.FindRef(Cell) == Tier; };
	TArray<FPuzzleSlotCarrier> Carriers;
	DecorOf.Reset();
	for (int32 Index = 0; Index < ArenaDecor.Num(); ++Index)
	{
		if (ArenaDecor[Index].Block == Block && InTier(ArenaDecor[Index].Cell))
		{
			Carriers.Add({GetWallSpotTransform(ArenaDecor[Index].Cell, ArenaDecor[Index].Dir), GetSlots(ArenaDecor[Index].Tile->Prefab),
				ArenaDecor[Index].Cell, true});
			DecorOf.Add(Index);
		}
	}
	for (int32 Index = 0; Index < Layout.Covers.Num(); ++Index)
	{
		const FLevelCoverSpot& Cover = Layout.Covers[Index];
		if (Cover.IsPillar() && Layout.GetBlockAt(Cover.Cell) == Block && InTier(Cover.Cell))
		{
			Carriers.Add({GetCoverTransform(Index), LevelTriggerSlots::Collect(GetCoverClass(Index)), Cover.Cell, false});
			DecorOf.Add(INDEX_NONE);
		}
	}
	for (const FLevelWallNiche& Niche : WallNiches)
	{
		const ULevelTile* Tile = Niche.Block == Block && InTier(Niche.Cell)
			? Spawner.PickWallNicheTile(Built[Niche.Piece], Niche, LevelTiles::MakePieceSeed(Layout.Seed, Niche.Piece)) : nullptr;
		if (Tile)
		{
			Carriers.Add({Geometry.GetFaceTransform(Niche.Cell, Niche.Dir), GetSlots(Tile->Prefab), Niche.Cell, false});
			DecorOf.Add(INDEX_NONE);
		}
	}
	return Carriers;
}

void ALevelRoomsBuilder::PlanSlotPass(const int32 Block, const int32 Tier, const TMap<FLevelCell, int32>& CellTiers, const TArray<FLevelRoomPiece>& Built,
	const FLevelPieceSpawner& Spawner, const TArray<FPuzzleSlotDecorOption>& Options, const TArray<const ULevelTile*>& OptionTiles,
	const TArray<int32>& PuzzleIndices, TArray<FPuzzleSlotNeed>& Rest, TSet<int32>& TakenDecor, FRandomStream& Random)
{
	using namespace LevelRoomsBuilderPuzzleSlots;
	TArray<int32> DecorOf;
	const TArray<FPuzzleSlotCarrier> Carriers = GatherSlotCarriers(Block, Tier, CellTiers, Built, Spawner, DecorOf);
	const FPuzzleSlotPlan Plan = PuzzleSlotPlanner::Plan(Carriers, Options, Rest, Random);
	for (const TPair<int32, int32>& Swap : Plan.Swapped)
	{
		ArenaDecor[DecorOf[Swap.Key]].Tile = OptionTiles[Swap.Value];
	}
	for (const TArray<FPuzzleSlotPick>& Picks : Plan.Triggers)
	{
		for (const FPuzzleSlotPick& Pick : Picks)
		{
			if (DecorOf.IsValidIndex(Pick.Carrier) && DecorOf[Pick.Carrier] != INDEX_NONE)
			{
				TakenDecor.Add(DecorOf[Pick.Carrier]);
			}
		}
	}
	Take(Plan, PuzzleIndices, Rest, PuzzleTriggerSpots);
}

void ALevelRoomsBuilder::PlanWallPass(const int32 Block, const int32 Tier, const bool bOnDecor, const TMap<FLevelCell, int32>& CellTiers,
	const TArray<int32>& PuzzleIndices, TArray<FPuzzleSlotNeed>& Rest, TSet<int32>& TakenDecor, FRandomStream& Random)
{
	using namespace LevelRoomsBuilderPuzzleSlots;
	TArray<FPuzzleSlotCarrier> Walls;
	TArray<int32> DecorOf;
	const TArray<FArenaWallSpot>& Spots = bOnDecor ? ArenaDecor : FreeArenaWalls;
	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		const FArenaWallSpot& Wall = Spots[Index];
		if (Wall.Block == Block && CellTiers.FindRef(Wall.Cell) == Tier && !(bOnDecor && (TakenDecor.Contains(Index) || !Wall.Tile)))
		{
			Walls.Add({GetWallSpotTransform(Wall.Cell, Wall.Dir), {MakeWallSlot()}, Wall.Cell, false});
			DecorOf.Add(Index);
		}
	}
	const FPuzzleSlotPlan Plan = PuzzleSlotPlanner::Plan(Walls, {}, Rest, Random);
	for (const TArray<FPuzzleSlotPick>& Picks : Plan.Triggers)
	{
		for (const FPuzzleSlotPick& Pick : Picks)
		{
			if (bOnDecor)
			{
				// The decor gives way to the trigger.
				ArenaDecor[DecorOf[Pick.Carrier]].Tile = nullptr;
			}
		}
	}
	Take(Plan, PuzzleIndices, Rest, PuzzleTriggerSpots);
}
