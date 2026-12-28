#include "LevelGen/Rooms/LevelRoomGrowth.h"

#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelRoomGraph.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"

TArray<int32> LevelRooms::FindCorridors(const FLevelRoomLayout& Layout, const int32 Zone)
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

int32 LevelRooms::GrowZoneCorridor(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, const TArray<int32>& Corridors,
	FRandomStream& Random)
{
	if (Corridors.IsEmpty())
	{
		return INDEX_NONE;
	}
	const int32 Anchor = Corridors[Random.RandRange(0, Corridors.Num() - 1)];
	const bool bStairs = Params.LayerCount > 1 && Random.FRand() < Params.StairsChance;
	return AttachBlock(Layout, Anchor, ELevelRoomKind::Corridor, Params.CorridorLength.Min, Params.CorridorLength.Roll(Random),
		Zone, ELevelDoorState::Open, bStairs ? ELevelAttachDirs::Vertical : ELevelAttachDirs::Faces, Random);
}

int32 LevelRooms::PlaceInsideFirst(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const FPlace Place)
{
	const int32 Inside = Place();
	if (Inside != INDEX_NONE || Params.Overflow <= 0)
	{
		return Inside;
	}
	const TGuardValue<int32> PastTheEdge(Layout.Space.Overflow, Params.Overflow);
	return Place();
}

int32 LevelRooms::PlaceAtFarCorridor(const FLevelRoomLayout& Layout, const int32 Zone, const FPlaceAtCorridor Place)
{
	const TMap<int32, int32> Distances = LevelRoomGraph::FindDistances(Layout, Layout.Entrance, LevelRoomGraph::AnyConnection);
	TArray<int32> Corridors = FindCorridors(Layout, Zone);
	Corridors.StableSort([&Distances](const int32 A, const int32 B) { return Distances.FindRef(A) > Distances.FindRef(B); });
	for (const int32 Corridor : Corridors)
	{
		const int32 Block = Place(Corridor);
		if (Block != INDEX_NONE)
		{
			return Block;
		}
	}
	return INDEX_NONE;
}

int32 LevelRooms::PlaceGrowingZone(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, FRandomStream& Random,
	const FPlaceAtCorridor Place)
{
	for (int32 Extra = 0; Extra <= ULevelGenSettings::Get().ZoneExtraGrowth; ++Extra)
	{
		const int32 Block = PlaceAtFarCorridor(Layout, Zone, Place);
		if (Block != INDEX_NONE)
		{
			return Block;
		}
		GrowZoneCorridor(Layout, Params, Zone, FindCorridors(Layout, Zone), Random);
	}
	return INDEX_NONE;
}
