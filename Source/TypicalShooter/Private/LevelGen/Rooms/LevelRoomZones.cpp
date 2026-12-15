#include "LevelGen/Rooms/LevelRoomZones.h"

#include "LevelGen/Rooms/LevelRoomGraph.h"
#include "LevelGen/Rooms/LevelRoomShafts.h"
#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"

namespace LevelRoomZonesImpl
{
	/** Tries per wanted block before a zone gives up growing (it keeps what it has). */
	constexpr int32 TriesPerBlock = 6;
	/** Extra blocks a zone may grow when what comes after it (arena / exit) does not fit. */
	constexpr int32 ExtraGrowth = 8;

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
		for (int32 Try = 0; Try < Target * TriesPerBlock && ZoneBlocks.Num() < Target; ++Try)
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

	/** PlaceAfterZone; while it does not fit the zone grows one more block (ExtraGrowth times at most). */
	int32 PlaceAfterGrownZone(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, const ELevelRoomKind Kind,
		const FLevelSizeRange& Size, const ELevelDoorState Door, FRandomStream& Random)
	{
		for (int32 Extra = 0; Extra <= ExtraGrowth; ++Extra)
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

	/** A big arena after the zone where it rises to two layers (LevelGenerationRules A5): the zone's corridors farthest
	 *  first, an arena that cannot rise is taken back; INDEX_NONE if none rises. */
	int32 PlaceRaisedArena(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, FRandomStream& Random,
		FRandomStream& Raise)
	{
		const TMap<int32, int32> Distances = LevelRoomGraph::FindDistances(Layout, Layout.Entrance, LevelRoomGraph::AnyConnection);
		TArray<int32> Corridors = FindCorridors(Layout, Zone);
		Corridors.StableSort([&Distances](const int32 A, const int32 B) { return Distances.FindRef(A) > Distances.FindRef(B); });
		for (const int32 Corridor : Corridors)
		{
			const int32 Arena = LevelRooms::AttachBlock(Layout, Corridor, ELevelRoomKind::BigArena, Params.BigArenaSize.Min,
				Params.BigArenaSize.Roll(Random), Zone, ELevelDoorState::Arena, ELevelAttachDirs::Faces, Random);
			if (Arena == INDEX_NONE)
			{
				continue;
			}
			if (LevelRooms::RaiseArena(Layout, Arena, Raise))
			{
				return Arena;
			}
			Layout.RemoveLastBlock();
		}
		return INDEX_NONE;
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
			const bool bLast = Zone == Params.ArenaCount;
			// Its own stream: the share does not shift the rest of the plan's rolls (LevelGenerationRules A5).
			FRandomStream Raise(HashCombine(GetTypeHash(Layout.Seed), HashCombine(GetTypeHash(Zone), GetTypeHash(FStringView(TEXT("LevelRoomTwoLayer"))))));
			const bool bRaise = !bLast && Raise.FRand() < Params.TwoLayerArenaShare;
			// A raised arena first where it fits over two layers; else a one layer one.
			const int32 Raised = bRaise ? PlaceRaisedArena(Layout, Params, Zone, Random, Raise) : INDEX_NONE;
			const int32 Next = Raised != INDEX_NONE ? Raised : bLast
				? PlaceAfterGrownZone(Layout, Params, Zone, ELevelRoomKind::MainExit, {1, 1}, ELevelDoorState::Unlocked, Random)
				: PlaceAfterGrownZone(Layout, Params, Zone, ELevelRoomKind::BigArena, Params.BigArenaSize, ELevelDoorState::Arena, Random);
			if (Next == INDEX_NONE)
			{
				return false;
			}
			if (bLast)
			{
				Layout.MainExit = Next;
			}
			else
			{
				Layout.BigArenas.Add(Next);
			}
			Root = Next;
			RootDoor = ELevelDoorState::Arena;
		}
		PlaceSmallArenas(Layout, Params, Random);
		PruneDeadEndCorridors(Layout);
		return true;
	}

	void PruneDeadEndCorridors(FLevelRoomLayout& Layout)
	{
		while (true)
		{
			TArray<int32> DeadEnds;
			for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
			{
				if (Layout.Blocks[Id].IsCorridor() && Layout.GetLinkedBlocks(Id).Num() < 2)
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
