#include "LevelGen/Rooms/LevelRoomVertical.h"

namespace LevelRoomVerticalImpl
{
	/** A corridor cell over Room that may bridge it: no stairs, not an earlier zone (the jump down skips nothing). */
	bool IsBridge(const FLevelRoomLayout& Layout, const FLevelBlock& Room, const FLevelCell& Cell)
	{
		const int32 Over = Layout.GetBlockAt(Cell);
		return Over != INDEX_NONE && Layout.Blocks[Over].IsCorridor() && !Layout.IsStairCell(Cell) && Layout.Blocks[Over].Zone >= Room.Zone;
	}

	/** The free cells right above Room's (its air) if every cell above is free or a bridge; else empty. */
	TArray<FLevelCell> GetAir(const FLevelRoomLayout& Layout, const FLevelBlock& Room)
	{
		TArray<FLevelCell> Air;
		for (const FLevelCell& Cell : Room.Cells)
		{
			const FLevelCell Up = LevelCells::GetNeighbor(Cell, ELevelCellDir::Up);
			if (Layout.IsFree(Up))
			{
				Air.Add(Up);
			}
			else if (!IsBridge(Layout, Room, Up))
			{
				return {};
			}
		}
		return Air;
	}

	/** A floor between two blocks: Cell and the one below are cells of two different blocks, no stairs, no secret room. */
	bool CanBeGrate(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		const FLevelCell Below = LevelCells::GetNeighbor(Cell, ELevelCellDir::Down);
		const int32 Upper = Layout.GetBlockAt(Cell);
		const int32 Lower = Layout.GetBlockAt(Below);
		return Upper != INDEX_NONE && Lower != INDEX_NONE && Upper != Lower && !Layout.IsStairCell(Cell) && !Layout.IsStairCell(Below)
			&& Layout.Blocks[Upper].Kind != ELevelRoomKind::Secret && Layout.Blocks[Lower].Kind != ELevelRoomKind::Secret;
	}

	/** Cell may look down on Room: a normal room / corridor cell without stairs, Room not of a later zone. */
	bool CanOverlook(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const int32 Room)
	{
		const int32 Block = Layout.GetBlockAt(Cell);
		if (Block == INDEX_NONE)
		{
			return false;
		}
		const FLevelBlock& From = Layout.Blocks[Block];
		return (From.IsCorridor() || From.Kind == ELevelRoomKind::Normal) && !Layout.IsStairCell(Cell) && Layout.Blocks[Room].Zone <= From.Zone;
	}
}

namespace LevelRooms
{
	void RaiseTallRooms(FLevelRoomLayout& Layout, const float TallRoomChance)
	{
		FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomTall")))));
		for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
		{
			const ELevelRoomKind Kind = Layout.Blocks[Id].Kind;
			// Rolled for every block so one room's fit does not shift the others' rolls.
			const bool bRoll = Random.FRand() < TallRoomChance;
			if (!bRoll || (Kind != ELevelRoomKind::Normal && Kind != ELevelRoomKind::BigArena) || !Layout.Blocks[Id].Ramps.IsEmpty())
			{
				continue;
			}
			const TArray<FLevelCell> Air = LevelRoomVerticalImpl::GetAir(Layout, Layout.Blocks[Id]);
			if (!Air.IsEmpty())
			{
				Layout.AddAir(Id, Air);
			}
		}
	}

	void PlaceGrates(FLevelRoomLayout& Layout, const float GrateShare)
	{
		FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomGrates")))));
		Layout.Grates.Reset();
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			for (const FLevelCell& Cell : Block.Cells)
			{
				const bool bRoll = Random.FRand() < GrateShare;
				if (bRoll && LevelRoomVerticalImpl::CanBeGrate(Layout, Cell))
				{
					Layout.Grates.Add(Cell);
				}
			}
		}
	}

	void FindOverlooks(FLevelRoomLayout& Layout)
	{
		Layout.Overlooks.Reset();
		for (int32 Room = 0; Room < Layout.Blocks.Num(); ++Room)
		{
			for (const FLevelCell& Air : Layout.Blocks[Room].Air)
			{
				for (int32 Dir = 0; Dir < 6; ++Dir)
				{
					const FLevelCell Cell = LevelCells::GetNeighbor(Air, LevelCells::FromIndex(Dir));
					if (LevelRoomVerticalImpl::CanOverlook(Layout, Cell, Room))
					{
						Layout.Overlooks.Add({Cell, LevelCells::FromIndex((Dir + 3) % 6), Room});
					}
				}
			}
		}
	}
}
