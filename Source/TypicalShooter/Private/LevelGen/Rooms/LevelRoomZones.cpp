#include "LevelGen/Rooms/LevelRoomZones.h"

#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelRoomGraph.h"
#include "LevelGen/Rooms/LevelRoomShafts.h"
#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "Algo/AllOf.h"
#include "Loot/LootRandom.h"

namespace LevelRoomZonesImpl
{
	TArray<int32> FindCorridors(const FLevelRoomLayout& Layout, const int32 Zone)
	{
		TArray<int32> Corridors;
		for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
		{
			if (Layout.Blocks[Id].IsCorridor() && (Zone == INDEX_NONE || Layout.Blocks[Id].Zone == Zone))
			{
				Corridors.Add(Id);
			}
		}
		return Corridors;
	}

	/** One more corridor attached to a random corridor of the zone (no normal rooms, BiomeSettings R10); INDEX_NONE if it
	 *  did not fit. */
	int32 GrowOne(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, const TArray<int32>& ZoneBlocks, FRandomStream& Random)
	{
		if (ZoneBlocks.IsEmpty())
		{
			return INDEX_NONE;
		}
		const int32 Anchor = ZoneBlocks[Random.RandRange(0, ZoneBlocks.Num() - 1)];
		const bool bStairs = Params.LayerCount > 1 && Random.FRand() < Params.StairsChance;
		return LevelRooms::AttachBlock(Layout, Anchor, ELevelRoomKind::Corridor, Params.CorridorLength.Min, Params.CorridorLength.Roll(Random),
			Zone, ELevelDoorState::Open, bStairs ? ELevelAttachDirs::Vertical : ELevelAttachDirs::Faces, Random);
	}

	/** A zone of corridors growing from Root (the entrance or the arena before it); false if nothing fits. */
	bool GrowZone(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, const int32 Root, const ELevelDoorState RootDoor,
		FRandomStream& Random)
	{
		// The entrance door on the asked face (LevelGenerationRules A4).
		const int32 OnlyFace = Root == Layout.Entrance ? Params.EntranceFace : INDEX_NONE;
		// A two layer arena is left from its terrace, the layer it was not entered on, if the zone fits there (A5).
		const TArray<FLevelRamp>& Ramps = Layout.Blocks[Root].Ramps;
		const int32 TerraceLayer = Ramps.IsEmpty() ? INDEX_NONE : Ramps[0].Cell.Layer + 1;
		auto AttachFirst = [&](const int32 OnlyLayer)
		{
			return LevelRooms::AttachBlock(Layout, Root, ELevelRoomKind::Corridor, Params.CorridorLength.Min, Params.CorridorLength.Roll(Random),
				Zone, RootDoor, ELevelAttachDirs::Faces, Random, OnlyFace, OnlyLayer);
		};
		int32 First = TerraceLayer != INDEX_NONE ? AttachFirst(TerraceLayer) : INDEX_NONE;
		First = First != INDEX_NONE ? First : AttachFirst(INDEX_NONE);
		if (First == INDEX_NONE)
		{
			return false;
		}
		TArray<int32> ZoneBlocks{First};
		const int32 Target = Params.ZoneBlocks.Roll(Random);
		for (int32 Try = 0; Try < Target * ULevelGenSettings::Get().ZoneTriesPerBlock && ZoneBlocks.Num() < Target; ++Try)
		{
			const int32 Block = GrowOne(Layout, Params, Zone, ZoneBlocks, Random);
			if (Block != INDEX_NONE)
			{
				ZoneBlocks.Add(Block);
			}
		}
		return true;
	}

	/** A block of Kind after the zone's corridor farthest from the entrance (the next that fits); INDEX_NONE if none fits. */
	int32 PlaceAfterZone(FLevelRoomLayout& Layout, const int32 Zone, const ELevelRoomKind Kind, const FLevelSizeRange& Size,
		const ELevelDoorState Door, FRandomStream& Random)
	{
		const TMap<int32, int32> Distances = LevelRoomGraph::FindDistances(Layout, Layout.Entrance, LevelRoomGraph::AnyConnection);
		TArray<int32> Corridors = FindCorridors(Layout, Zone);
		Corridors.StableSort([&Distances](const int32 A, const int32 B) { return Distances.FindRef(A) > Distances.FindRef(B); });
		for (const int32 Corridor : Corridors)
		{
			const int32 Block = Kind == ELevelRoomKind::MainExit
				? LevelRooms::AttachShaft(Layout, Corridor, Kind, Zone, Door, Random)
				: LevelRooms::AttachBlock(Layout, Corridor, Kind, Size.Min, Size.Roll(Random), Zone, Door, ELevelAttachDirs::Faces, Random);
			if (Block != INDEX_NONE)
			{
				return Block;
			}
		}
		return INDEX_NONE;
	}

	/** PlaceAfterZone; while it does not fit the zone grows one more block (ZoneExtraGrowth times at most). */
	int32 PlaceAfterGrownZone(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, const ELevelRoomKind Kind,
		const FLevelSizeRange& Size, const ELevelDoorState Door, FRandomStream& Random)
	{
		for (int32 Extra = 0; Extra <= ULevelGenSettings::Get().ZoneExtraGrowth; ++Extra)
		{
			const int32 Block = PlaceAfterZone(Layout, Zone, Kind, Size, Door, Random);
			if (Block != INDEX_NONE)
			{
				return Block;
			}
			GrowOne(Layout, Params, Zone, FindCorridors(Layout, Zone), Random);
		}
		return INDEX_NONE;
	}

	/** Whether every cell right above the block is free (room for a tall arena's air, BiomeSettings R10a). */
	bool HasFreeAbove(const FLevelRoomLayout& Layout, const FLevelBlock& Block)
	{
		return Algo::AllOf(Block.Cells, [&Layout](const FLevelCell& Cell) { return Layout.IsFree(LevelCells::GetNeighbor(Cell, ELevelCellDir::Up)); });
	}

	/** An arena to place: its kind and what its style says. */
	struct FArenaRequest
	{
		ELevelRoomKind Kind = ELevelRoomKind::BigArena;
		FLevelSizeRange Size;
		ELevelRoomHeight Height = ELevelRoomHeight::OneLayer;
	};

	/** The arena after the zone where it can stand as high as its style asks (two layers: raised now, LevelGenerationRules
	 *  A5; tall: free above, its air is taken once the plan is complete): the zone's corridors farthest first, an arena
	 *  that does not fit is taken back; INDEX_NONE if none fits. */
	int32 PlaceRaisedArena(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, const FArenaRequest& Request,
		FRandomStream& Random, FRandomStream& Raise)
	{
		const TMap<int32, int32> Distances = LevelRoomGraph::FindDistances(Layout, Layout.Entrance, LevelRoomGraph::AnyConnection);
		TArray<int32> Corridors = FindCorridors(Layout, Zone);
		Corridors.StableSort([&Distances](const int32 A, const int32 B) { return Distances.FindRef(A) > Distances.FindRef(B); });
		for (const int32 Corridor : Corridors)
		{
			const int32 Arena = LevelRooms::AttachBlock(Layout, Corridor, Request.Kind, Request.Size.Min,
				Request.Size.Roll(Random), Zone, ELevelDoorState::Arena, ELevelAttachDirs::Faces, Random);
			if (Arena == INDEX_NONE)
			{
				continue;
			}
			const bool bFits = Request.Height == ELevelRoomHeight::TwoLayer ? LevelRooms::RaiseArena(Layout, Arena, Params.TwoLayer, Raise) : HasFreeAbove(Layout, Layout.Blocks[Arena]);
			if (bFits)
			{
				return Arena;
			}
			Layout.RemoveLastBlock();
		}
		return INDEX_NONE;
	}

	/** A weighted entry of Options; INDEX_NONE if none has weight. */
	int32 PickHeightOption(const TArray<FLevelRoomHeightOption>& Options, FRandomStream& Random)
	{
		TArray<float> Weights;
		for (const FLevelRoomHeightOption& Option : Options)
		{
			Weights.Add(Option.Weight);
		}
		return LootRandom::PickWeightedIndex(Random, Weights);
	}

	/** The zone's rolls for raising its arena: a stream of their own, so a style's height does not shift the rest of the
	 *  plan's rolls (LevelGenerationRules A5). */
	FRandomStream MakeRaiseStream(const FLevelRoomLayout& Layout, const int32 Zone)
	{
		return FRandomStream(HashCombine(GetTypeHash(Layout.Seed), LevelSeeds::Salt(Zone, ELevelSeedStream::LevelRoomTwoLayer)));
	}

	/** A raised arena first where it fits as high as its style asks, else a one layer one; INDEX_NONE if none fits. */
	int32 PlaceArena(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, const FArenaRequest& Request,
		FRandomStream& Random, FRandomStream& Raise)
	{
		int32 Arena = Request.Height != ELevelRoomHeight::OneLayer ? PlaceRaisedArena(Layout, Params, Zone, Request, Random, Raise) : INDEX_NONE;
		if (Arena == INDEX_NONE)
		{
			Arena = PlaceAfterGrownZone(Layout, Params, Zone, Request.Kind, Request.Size, ELevelDoorState::Arena, Random);
		}
		if (Arena != INDEX_NONE)
		{
			Layout.Blocks[Arena].Height = Request.Height;
		}
		return Arena;
	}

	/** The big arena ending the zone; INDEX_NONE if it does not fit. */
	int32 PlaceBigArena(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, FRandomStream& Random)
	{
		FRandomStream Raise = MakeRaiseStream(Layout, Zone);
		// The arena's style entry first: its height decides how the arena is placed (BiomeSettings R10a).
		const int32 Entry = PickHeightOption(Params.BigArenaHeights, Raise);
		const ELevelRoomHeight Height = Entry != INDEX_NONE ? Params.BigArenaHeights[Entry].Height : ELevelRoomHeight::OneLayer;
		const int32 Arena = PlaceArena(Layout, Params, Zone, {ELevelRoomKind::BigArena, Params.BigArenaSize, Height}, Random, Raise);
		if (Arena != INDEX_NONE)
		{
			Layout.BigArenas.Add(Arena);
			Layout.Blocks[Arena].StyleEntry = Entry;
		}
		return Arena;
	}

	/** The last zone's end (BossArena R1, R4): the boss arena at its farthest corridor, then the main exit; false if one does not fit. */
	bool PlaceLevelEnd(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
	{
		const int32 Zone = Params.ArenaCount;
		FRandomStream Raise = MakeRaiseStream(Layout, Zone);
		Layout.BossArena = PlaceArena(Layout, Params, Zone, {ELevelRoomKind::BossArena, Params.BossArenaSize, Params.BossArenaHeight}, Random, Raise);
		if (Layout.BossArena == INDEX_NONE)
		{
			return false;
		}
		Layout.MainExit = PlaceAfterGrownZone(Layout, Params, Zone, ELevelRoomKind::MainExit, {1, 1}, ELevelDoorState::Unlocked, Random);
		return Layout.MainExit != INDEX_NONE;
	}

	void PlaceSmallArenas(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
	{
		for (int32 Index = 0; Index < Params.SmallArenaCount; ++Index)
		{
			TArray<int32> Corridors = FindCorridors(Layout, INDEX_NONE);
			for (int32 Shuffle = Corridors.Num() - 1; Shuffle > 0; --Shuffle)
			{
				Corridors.Swap(Shuffle, Random.RandRange(0, Shuffle));
			}
			for (const int32 Corridor : Corridors)
			{
				if (LevelRooms::AttachBlock(Layout, Corridor, ELevelRoomKind::SmallArena, Params.SmallArenaSize.Min, Params.SmallArenaSize.Roll(Random),
					Layout.Blocks[Corridor].Zone, ELevelDoorState::Arena, ELevelAttachDirs::Faces, Random) != INDEX_NONE)
				{
					break;
				}
			}
		}
	}

	/**
	 * The entrance shaft on a random hex (with room for a door on EntranceFace, if given); its door goes on whichever layer
	 * the first corridor fits.
	 */
	bool PlaceEntrance(FLevelRoomLayout& Layout, const int32 EntranceFace, FRandomStream& Random)
	{
		const TArray<FLevelCell> Cells = Layout.Space.GetCells().FilterByPredicate([&Layout, EntranceFace](const FLevelCell& Cell)
		{
			return Cell.Layer == 0 && (EntranceFace == INDEX_NONE || Layout.IsFree(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(EntranceFace))));
		});
		if (Cells.IsEmpty())
		{
			return false;
		}
		Layout.Entrance = Layout.AddBlock(ELevelRoomKind::Entrance, LevelRooms::MakeShaftColumn(Layout, Cells[Random.RandRange(0, Cells.Num() - 1)].Hex), 0);
		return true;
	}
}

namespace LevelRooms
{
	bool BuildPlan(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
	{
		using namespace LevelRoomZonesImpl;
		Layout.Space.Radius = Params.Radius;
		Layout.Space.LayerCount = Params.LayerCount;
		Layout.CorridorStraightChance = Params.CorridorStraightChance;
		if (!PlaceEntrance(Layout, Params.EntranceFace, Random))
		{
			return false;
		}
		int32 Root = Layout.Entrance;
		ELevelDoorState RootDoor = ELevelDoorState::Open;
		for (int32 Zone = 0; Zone <= Params.ArenaCount; ++Zone)
		{
			if (!GrowZone(Layout, Params, Zone, Root, RootDoor, Random))
			{
				return false;
			}
			if (Zone == Params.ArenaCount)
			{
				break;
			}
			Root = PlaceBigArena(Layout, Params, Zone, Random);
			if (Root == INDEX_NONE)
			{
				return false;
			}
			RootDoor = ELevelDoorState::Arena;
		}
		if (!PlaceLevelEnd(Layout, Params, Random))
		{
			return false;
		}
		PlaceSmallArenas(Layout, Params, Random);
		PruneDeadEndCorridors(Layout);
		return true;
	}

	bool BuildFinalePlan(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
	{
		Layout.Space.Radius = Params.Radius;
		Layout.Space.LayerCount = Params.LayerCount;
		Layout.bFinale = true;
		if (!LevelRoomZonesImpl::PlaceEntrance(Layout, Params.EntranceFace, Random))
		{
			return false;
		}
		// A raised arena on the lowest layer: over the shaft's top one there is no room for its height.
		const int32 OnlyLayer = Params.BossArenaHeight != ELevelRoomHeight::OneLayer ? 0 : INDEX_NONE;
		const int32 Arena = AttachBlock(Layout, Layout.Entrance, ELevelRoomKind::BossArena, Params.BossArenaSize.Min, Params.BossArenaSize.Roll(Random),
			0, ELevelDoorState::Arena, ELevelAttachDirs::Faces, Random, Params.EntranceFace, OnlyLayer);
		if (Arena == INDEX_NONE)
		{
			return false;
		}
		Layout.BossArena = Arena;
		Layout.Blocks[Arena].Height = Params.BossArenaHeight;
		if (Params.BossArenaHeight == ELevelRoomHeight::TwoLayer)
		{
			// One layer where the second does not fit.
			FRandomStream Raise = LevelRoomZonesImpl::MakeRaiseStream(Layout, Layout.Blocks[Arena].Zone);
			RaiseArena(Layout, Arena, Params.TwoLayer, Raise);
		}
		Layout.MainRoute = {Layout.Entrance, Arena};
		return true;
	}

	void PruneDeadEndCorridors(FLevelRoomLayout& Layout)
	{
		while (true)
		{
			TArray<int32> DeadEnds;
			for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
			{
				if (Layout.Blocks[Id].IsCorridor() && Layout.GetLinkedBlocks(Id).Num() <= 1)
				{
					DeadEnds.Add(Id);
				}
			}
			if (DeadEnds.IsEmpty())
			{
				return;
			}
			Layout.RemoveBlocks(DeadEnds);
		}
	}
}
