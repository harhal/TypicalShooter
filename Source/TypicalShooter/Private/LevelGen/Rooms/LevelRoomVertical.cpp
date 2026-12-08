#include "LevelGen/Rooms/LevelRoomVertical.h"

namespace LevelRoomVerticalImpl
{
	/** The cells right above Block's, if all are free; else empty. */
	TArray<FLevelCell> GetFreeAbove(const FLevelRoomLayout& Layout, const FLevelBlock& Block)
	{
		TArray<FLevelCell> Above;
		for (const FLevelCell& Cell : Block.Cells)
		{
			const FLevelCell Up = LevelCells::GetNeighbor(Cell, ELevelCellDir::Up);
			if (!Layout.IsFree(Up))
			{
				return {};
			}
			Above.Add(Up);
		}
		return Above;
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
			// Rolled for every candidate so one room's fit does not shift the others' rolls.
			const bool bRoll = Random.FRand() < TallRoomChance;
			if (!bRoll || (Kind != ELevelRoomKind::Normal && Kind != ELevelRoomKind::BigArena))
			{
				continue;
			}
			const TArray<FLevelCell> Above = LevelRoomVerticalImpl::GetFreeAbove(Layout, Layout.Blocks[Id]);
			if (!Above.IsEmpty())
			{
				Layout.AddAir(Id, Above);
			}
		}
	}
}
