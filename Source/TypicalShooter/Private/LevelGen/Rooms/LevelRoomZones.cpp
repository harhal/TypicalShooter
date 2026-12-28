#include "LevelGen/Rooms/LevelRoomZones.h"

#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelRoomArenaPlace.h"
#include "LevelGen/Rooms/LevelRoomBossPlace.h"
#include "LevelGen/Rooms/LevelRoomCorridorPath.h"
#include "LevelGen/Rooms/LevelRoomGrowth.h"
#include "LevelGen/Rooms/LevelRoomShafts.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"

namespace LevelRoomZonesImpl
{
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
		First = First != INDEX_NONE ? First : LevelRooms::PlaceInsideFirst(Layout, Params, [&] { return AttachFirst(INDEX_NONE); });
		if (First == INDEX_NONE)
		{
			return false;
		}
		TArray<int32> ZoneBlocks{First};
		const int32 Target = Params.ZoneBlocks.Roll(Random);
		for (int32 Try = 0; Try < Target * ULevelGenSettings::Get().ZoneTriesPerBlock && ZoneBlocks.Num() < Target; ++Try)
		{
			const int32 Block = LevelRooms::GrowZoneCorridor(Layout, Params, Zone, ZoneBlocks, Random);
			if (Block != INDEX_NONE)
			{
				ZoneBlocks.Add(Block);
			}
		}
		return true;
	}

	/** The last zone's end (ArenaCores R14, BossArena R4): its corridors reach the boss arena, then the main exit; false if one does not fit. */
	bool PlaceLevelEnd(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
	{
		const int32 Zone = Params.ArenaCount;
		LevelRooms::FLevelCorridorPathRequest Way;
		Way.From = LevelRooms::FindCorridors(Layout, Zone);
		Way.Target = Layout.BossArena;
		Way.Zone = Zone;
		Way.Length = Params.CorridorLength;
		if (LevelRooms::PlaceInsideFirst(Layout, Params,
			[&] { return LevelRooms::LayCorridorTo(Layout, Way, Random) ? Layout.BossArena : INDEX_NONE; }) == INDEX_NONE)
		{
			return false;
		}
		Layout.MainExit = LevelRooms::PlaceInsideFirst(Layout, Params, [&]
		{
			return LevelRooms::PlaceGrowingZone(Layout, Params, Zone, Random, [&](const int32 Corridor)
			{
				return LevelRooms::AttachShaft(Layout, Corridor, ELevelRoomKind::MainExit, Zone, ELevelDoorState::Unlocked, Random);
			});
		});
		return Layout.MainExit != INDEX_NONE;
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
		Layout.BossArena = PlaceBossArena(Layout, Params, Random);
		if (Layout.BossArena == INDEX_NONE)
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
