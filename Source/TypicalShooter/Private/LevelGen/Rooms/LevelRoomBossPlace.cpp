#include "LevelGen/Rooms/LevelRoomBossPlace.h"

#include "Algo/AllOf.h"
#include "HhGridFunctions.h"
#include "LevelGen/Rooms/LevelRoomShapes.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/LevelRoomTemplates.h"
#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"

namespace LevelRoomBossPlaceImpl
{
	struct FPlace
	{
		FLevelCell Anchor;
		int32 Steps = 0;
	};

	/** The places whose cells are free, only the farthest from the entrance. */
	class FFarthest
	{
	public:
		FFarthest(const FLevelRoomLayout& InLayout, const bool bInNeedsLayerAbove) : Layout(InLayout), bNeedsLayerAbove(bInNeedsLayerAbove) {}

		void Add(const FPlace& Place, const TArray<FLevelCell>& Cells)
		{
			if (!Algo::AllOf(Cells, [this](const FLevelCell& Cell) { return IsFree(Cell); }))
			{
				return;
			}
			const int32 PlaceDistance = LevelRooms::GetDistanceToEntrance(Layout, Cells);
			if (PlaceDistance > Distance)
			{
				Distance = PlaceDistance;
				Places.Reset();
			}
			if (PlaceDistance == Distance)
			{
				Places.Add(Place);
			}
		}

		TOptional<FPlace> Pick(FRandomStream& Random) const
		{
			return Places.IsEmpty() ? TOptional<FPlace>() : Places[Random.RandRange(0, Places.Num() - 1)];
		}

	private:
		bool IsFree(const FLevelCell& Cell) const
		{
			return Layout.IsFree(Cell) && (!bNeedsLayerAbove || Layout.IsFree(LevelCells::GetNeighbor(Cell, ELevelCellDir::Up)));
		}

		const FLevelRoomLayout& Layout;
		bool bNeedsLayerAbove = false;
		int32 Distance = INDEX_NONE;
		TArray<FPlace> Places;
	};

	/** The first core that fits, in the style's order. */
	int32 PlaceCore(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const bool bNeedsLayerAbove, FRandomStream& Random)
	{
		for (const int32 Index : LevelArenaOptions::OrderCores(Params.BossArenaStyle, Random))
		{
			const FLevelArenaCoreOption& Core = Params.BossArenaStyle.Cores[Index];
			FFarthest Farthest(Layout, bNeedsLayerAbove);
			for (const FLevelCell& Anchor : Layout.Space.GetCells())
			{
				for (int32 Steps = 0; Steps < HexFaces::Num; ++Steps)
				{
					TArray<FLevelCell> Cells;
					for (const FLevelPlacedTileCell& Placed : LevelTileCells::Place(Core.Cells, Anchor, Steps))
					{
						Cells.Add(Placed.Cell);
					}
					Farthest.Add({Anchor, Steps}, Cells);
				}
			}
			if (const TOptional<FPlace> Place = Farthest.Pick(Random))
			{
				return LevelRooms::AddTemplateBlock(Layout, ELevelRoomKind::BossArena, Core.Cells, Params.ArenaCount, {Core.Entry, Place->Anchor, Place->Steps});
			}
		}
		return INDEX_NONE;
	}

	/** A room grown around a free hex of seven cells. */
	int32 PlaceGrown(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const bool bNeedsLayerAbove, FRandomStream& Random)
	{
		FFarthest Farthest(Layout, bNeedsLayerAbove);
		for (const FLevelCell& Center : Layout.Space.GetCells())
		{
			TArray<FLevelCell> Cells = LevelCells::GetFaceNeighbors(Center);
			Cells.Add(Center);
			Farthest.Add({Center}, Cells);
		}
		const TOptional<FPlace> Place = Farthest.Pick(Random);
		if (!Place)
		{
			return INDEX_NONE;
		}
		const TArray<FLevelCell> Cells = LevelRoomShapes::GrowRoom(Place->Anchor, Params.BossArenaSize.Roll(Random), true,
			[&Layout](const FLevelCell& Cell) { return Layout.IsFree(Cell); }, Random);
		return Cells.Num() < Params.BossArenaSize.Min ? INDEX_NONE : Layout.AddBlock(ELevelRoomKind::BossArena, Cells, Params.ArenaCount);
	}

	int32 PlaceShape(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const bool bNeedsLayerAbove, FRandomStream& Random)
	{
		return Params.BossArenaStyle.Cores.IsEmpty() ? PlaceGrown(Layout, Params, bNeedsLayerAbove, Random) : PlaceCore(Layout, Params, bNeedsLayerAbove, Random);
	}
}

int32 LevelRooms::GetDistanceToEntrance(const FLevelRoomLayout& Layout, const TArray<FLevelCell>& Cells)
{
	const FHhAxialCoord Entrance = Layout.Blocks[Layout.Entrance].Cells[0].Hex;
	int32 Distance = MAX_int32;
	for (const FLevelCell& Cell : Cells)
	{
		Distance = FMath::Min(Distance, UHhGridFunctions::GetHexDistance(Cell.Hex, Entrance));
	}
	return Distance;
}

int32 LevelRooms::PlaceBossArena(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
{
	using namespace LevelRoomBossPlaceImpl;
	const bool bRaised = Params.BossArenaHeight != ELevelRoomHeight::OneLayer;
	int32 Arena = bRaised ? PlaceShape(Layout, Params, true, Random) : INDEX_NONE;
	const bool bHasLayerAbove = Arena != INDEX_NONE;
	Arena = bHasLayerAbove ? Arena : PlaceShape(Layout, Params, false, Random);
	if (Arena == INDEX_NONE)
	{
		return INDEX_NONE;
	}
	Layout.Blocks[Arena].Height = Params.BossArenaHeight;
	if (bHasLayerAbove && Params.BossArenaHeight == ELevelRoomHeight::TwoLayer)
	{
		RaiseArena(Layout, Arena, Params.TwoLayer, Random);
	}
	else if (bHasLayerAbove)
	{
		// Now: the corridors to come would take it.
		TArray<FLevelCell> Air;
		for (const FLevelCell& Cell : Layout.Blocks[Arena].Cells)
		{
			Air.Add(LevelCells::GetNeighbor(Cell, ELevelCellDir::Up));
		}
		Layout.AddAir(Arena, Air);
	}
	return Arena;
}
