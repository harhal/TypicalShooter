#include "LevelGen/Rooms/LevelRoomArenaPlace.h"

#include "Algo/AllOf.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelRoomGrowth.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/LevelRoomTemplates.h"
#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"

namespace LevelRoomArenaPlaceImpl
{
	/** Whether every cell right above the block is free (room for a tall arena's air, BiomeSettings R10a). */
	bool HasFreeAbove(const FLevelRoomLayout& Layout, const FLevelBlock& Block)
	{
		return Algo::AllOf(Block.Cells, [&Layout](const FLevelCell& Cell) { return Layout.IsFree(LevelCells::GetNeighbor(Cell, ELevelCellDir::Up)); });
	}

	/** Attaches an arena to Corridor; bRaised: only where it stands as high as its style asks. */
	using FAttach = TFunctionRef<int32(int32 /*Corridor*/, bool /*bRaised*/)>;

	/** As high as the style asks where that fits, else in one layer; INDEX_NONE if neither. */
	int32 PlaceArena(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, const ELevelRoomHeight Height,
		FRandomStream& Random, const FAttach Attach)
	{
		using namespace LevelRooms;
		int32 Arena = Height == ELevelRoomHeight::OneLayer ? INDEX_NONE
			: PlaceInsideFirst(Layout, Params, [&] { return PlaceAtFarCorridor(Layout, Zone, [&](const int32 Corridor) { return Attach(Corridor, true); }); });
		if (Arena == INDEX_NONE)
		{
			Arena = PlaceInsideFirst(Layout, Params,
				[&] { return PlaceGrowingZone(Layout, Params, Zone, Random, [&](const int32 Corridor) { return Attach(Corridor, false); }); });
		}
		if (Arena != INDEX_NONE)
		{
			Layout.Blocks[Arena].Height = Height;
		}
		return Arena;
	}

	/** A grown room; two layers are raised now (LevelGenerationRules A5), a tall one's air is taken once the plan is complete. */
	int32 AttachGrown(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Corridor, const ELevelRoomHeight Height,
		FRandomStream& Random, FRandomStream& Raise)
	{
		const int32 Arena = LevelRooms::AttachBlock(Layout, Corridor, ELevelRoomKind::BigArena, Params.BigArenaSize.Min,
			Params.BigArenaSize.Roll(Random), Layout.Blocks[Corridor].Zone, ELevelDoorState::Arena, ELevelAttachDirs::Faces, Random);
		if (Arena == INDEX_NONE || Height == ELevelRoomHeight::OneLayer)
		{
			return Arena;
		}
		const bool bFits = Height == ELevelRoomHeight::TwoLayer ? LevelRooms::RaiseArena(Layout, Arena, Params.TwoLayer, Raise)
			: HasFreeAbove(Layout, Layout.Blocks[Arena]);
		if (bFits)
		{
			return Arena;
		}
		Layout.RemoveLastBlock();
		return INDEX_NONE;
	}

	/** The zone's rolls for its arena's style and height: a stream of their own, so they do not shift the rest of the plan's
	 *  rolls (LevelGenerationRules A5). */
	FRandomStream MakeRaiseStream(const FLevelRoomLayout& Layout, const int32 Zone)
	{
		return FRandomStream(HashCombine(GetTypeHash(Layout.Seed), LevelSeeds::Salt(Zone, ELevelSeedStream::LevelRoomTwoLayer)));
	}

	/** An arena of the shape of Core at Corridor. */
	int32 AttachCore(FLevelRoomLayout& Layout, const ELevelRoomKind Kind, const FLevelArenaCoreOption& Core, const int32 Corridor,
		const bool bNeedsLayerAbove, FRandomStream& Random)
	{
		LevelRooms::FLevelTemplateRequest Request;
		Request.Kind = Kind;
		Request.Cells = Core.Cells;
		Request.Zone = Layout.Blocks[Corridor].Zone;
		Request.Entry = Core.Entry;
		Request.bNeedsLayerAbove = bNeedsLayerAbove;
		return LevelRooms::AttachTemplate(Layout, Corridor, Request, Random);
	}

	/** The first of the style's cores that fits, in their order (ArenaCores R3). */
	int32 PlaceBigCore(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, const FLevelArenaStyleOption& Style,
		FRandomStream& Random, FRandomStream& Raise)
	{
		for (const int32 Core : LevelArenaOptions::OrderCores(Style, Raise))
		{
			const int32 Arena = PlaceArena(Layout, Params, Zone, Style.Height, Random, [&](const int32 Corridor, const bool bRaised)
			{
				return AttachCore(Layout, ELevelRoomKind::BigArena, Style.Cores[Core], Corridor, bRaised, Random);
			});
			if (Arena != INDEX_NONE)
			{
				return Arena;
			}
		}
		return INDEX_NONE;
	}

	TArray<int32> ShuffleCorridors(const FLevelRoomLayout& Layout, FRandomStream& Random)
	{
		TArray<int32> Corridors = LevelRooms::FindCorridors(Layout, INDEX_NONE);
		for (int32 Shuffle = Corridors.Num() - 1; Shuffle > 0; --Shuffle)
		{
			Corridors.Swap(Shuffle, Random.RandRange(0, Shuffle));
		}
		return Corridors;
	}

	int32 AttachSmallCore(FLevelRoomLayout& Layout, const FLevelArenaStyleOption& Style, FRandomStream& Random, FRandomStream& StyleRandom)
	{
		for (const int32 Core : LevelArenaOptions::OrderCores(Style, StyleRandom))
		{
			for (const int32 Corridor : ShuffleCorridors(Layout, Random))
			{
				const int32 Arena = AttachCore(Layout, ELevelRoomKind::SmallArena, Style.Cores[Core], Corridor, false, Random);
				if (Arena != INDEX_NONE)
				{
					return Arena;
				}
			}
		}
		return INDEX_NONE;
	}

	int32 AttachSmallGrown(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
	{
		for (const int32 Corridor : ShuffleCorridors(Layout, Random))
		{
			const int32 Arena = LevelRooms::AttachBlock(Layout, Corridor, ELevelRoomKind::SmallArena, Params.SmallArenaSize.Min,
				Params.SmallArenaSize.Roll(Random), Layout.Blocks[Corridor].Zone, ELevelDoorState::Arena, ELevelAttachDirs::Faces, Random);
			if (Arena != INDEX_NONE)
			{
				return Arena;
			}
		}
		return INDEX_NONE;
	}
}

int32 LevelRooms::PlaceBigArena(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Zone, FRandomStream& Random)
{
	using namespace LevelRoomArenaPlaceImpl;
	FRandomStream Raise = MakeRaiseStream(Layout, Zone);
	// The arena's style entry first: its height decides how the arena is placed (BiomeSettings R10a).
	const int32 Entry = LevelArenaOptions::PickStyle(Params.BigArenaStyles, Raise);
	const FLevelArenaStyleOption Style = Entry != INDEX_NONE ? Params.BigArenaStyles[Entry] : FLevelArenaStyleOption();
	const bool bCore = !Style.Cores.IsEmpty() && Style.Height != ELevelRoomHeight::TwoLayer;
	const int32 Arena = bCore ? PlaceBigCore(Layout, Params, Zone, Style, Random, Raise)
		: PlaceArena(Layout, Params, Zone, Style.Height, Random, [&](const int32 Corridor, const bool bRaised)
	{
		return AttachGrown(Layout, Params, Corridor, bRaised ? Style.Height : ELevelRoomHeight::OneLayer, Random, Raise);
	});
	if (Arena != INDEX_NONE)
	{
		Layout.BigArenas.Add(Arena);
		Layout.Blocks[Arena].StyleEntry = Entry;
	}
	return Arena;
}

void LevelRooms::PlaceSmallArenas(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
{
	using namespace LevelRoomArenaPlaceImpl;
	// The styles' own stream: they do not shift the plan's rolls (ArenaCores R2).
	FRandomStream StyleRandom = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomArenaStyles);
	for (int32 Index = 0; Index < Params.SmallArenaCount; ++Index)
	{
		const int32 Entry = LevelArenaOptions::PickStyle(Params.SmallArenaStyles, StyleRandom);
		const bool bCore = Entry != INDEX_NONE && !Params.SmallArenaStyles[Entry].Cores.IsEmpty();
		const int32 Arena = bCore ? AttachSmallCore(Layout, Params.SmallArenaStyles[Entry], Random, StyleRandom)
			: AttachSmallGrown(Layout, Params, Random);
		if (Arena != INDEX_NONE)
		{
			Layout.Blocks[Arena].StyleEntry = Entry;
		}
	}
}
