#include "LevelGen/Rooms/LevelRoomShapes.h"

#include "Algo/AllOf.h"
#include "Algo/AnyOf.h"

namespace LevelRoomShapesImpl
{
	int32 CountTouching(const FLevelCell& Cell, const TSet<FLevelCell>& Cells)
	{
		int32 Count = 0;
		for (const FLevelCell& Neighbor : LevelCells::GetFaceNeighbors(Cell))
		{
			Count += Cells.Contains(Neighbor) ? 1 : 0;
		}
		return Count;
	}

	/** Centre of a free radius 1 hex containing Seed (Seed first, then its neighbours in random order); false if none. */
	bool FindFatCore(const FLevelCell& Seed, LevelRoomShapes::FIsFree IsFree, FRandomStream& Random, FLevelCell& OutCenter)
	{
		TArray<FLevelCell> Centers = LevelCells::GetFaceNeighbors(Seed);
		for (int32 Index = Centers.Num() - 1; Index > 0; --Index)
		{
			Centers.Swap(Index, Random.RandRange(0, Index));
		}
		Centers.Insert(Seed, 0);
		for (const FLevelCell& Center : Centers)
		{
			if (IsFree(Center) && Algo::AllOf(LevelCells::GetFaceNeighbors(Center), [&IsFree](const FLevelCell& Cell) { return IsFree(Cell); }))
			{
				OutCenter = Center;
				return true;
			}
		}
		return false;
	}

	/** Free face neighbours of the room touching most room cells; empty if none. */
	TArray<FLevelCell> FindBestCandidates(const TArray<FLevelCell>& Room, const TSet<FLevelCell>& RoomSet, LevelRoomShapes::FIsFree IsFree)
	{
		TArray<FLevelCell> Best;
		int32 BestTouching = 0;
		for (const FLevelCell& Cell : Room)
		{
			for (const FLevelCell& Neighbor : LevelCells::GetFaceNeighbors(Cell))
			{
				if (RoomSet.Contains(Neighbor) || Best.Contains(Neighbor) || !IsFree(Neighbor))
				{
					continue;
				}
				const int32 Touching = CountTouching(Neighbor, RoomSet);
				if (Touching > BestTouching)
				{
					Best.Reset();
					BestTouching = Touching;
				}
				if (Touching == BestTouching)
				{
					Best.Add(Neighbor);
				}
			}
		}
		return Best;
	}
}

namespace LevelRoomShapes
{
	TArray<FLevelCell> GrowRoom(const FLevelCell& Seed, const int32 TargetSize, const bool bFatCore, FIsFree IsFree, FRandomStream& Random)
	{
		using namespace LevelRoomShapesImpl;
		TArray<FLevelCell> Room;
		if (bFatCore)
		{
			FLevelCell Center;
			if (!FindFatCore(Seed, IsFree, Random, Center))
			{
				return Room;
			}
			Room.Add(Center);
			Room.Append(LevelCells::GetFaceNeighbors(Center));
		}
		else
		{
			Room.Add(Seed);
		}
		TSet<FLevelCell> RoomSet(Room);
		while (Room.Num() < TargetSize)
		{
			const TArray<FLevelCell> Candidates = FindBestCandidates(Room, RoomSet, IsFree);
			if (Candidates.IsEmpty())
			{
				break;
			}
			const FLevelCell& Next = Candidates[Random.RandRange(0, Candidates.Num() - 1)];
			Room.Add(Next);
			RoomSet.Add(Next);
		}
		return Room;
	}

	TArray<FLevelCell> GrowCorridor(const FLevelCell& Seed, const int32 TargetLength, FIsFree IsFree, FRandomStream& Random, const float StraightChance,
		const int32 FirstDir)
	{
		TArray<FLevelCell> Chain{Seed};
		TSet<FLevelCell> ChainSet{Seed};
		int32 LastDir = Random.RandRange(0, HexFaces::Num - 1);
		while (Chain.Num() < TargetLength)
		{
			TArray<int32> Dirs;
			for (int32 Dir = 0; Dir < HexFaces::Num; ++Dir)
			{
				const FLevelCell Next = LevelCells::GetNeighbor(Chain.Last(), LevelCells::FromIndex(Dir));
				if (IsFree(Next) && !ChainSet.Contains(Next) && LevelRoomShapesImpl::CountTouching(Next, ChainSet) == 1)
				{
					Dirs.Add(Dir);
				}
			}
			if (FirstDir != INDEX_NONE && Chain.Num() == 1)
			{
				Dirs = Dirs.Contains(FirstDir) ? TArray<int32>{FirstDir} : TArray<int32>();
			}
			if (Dirs.IsEmpty())
			{
				break;
			}
			const bool bStraight = Dirs.Contains(LastDir) && Random.FRand() < StraightChance;
			LastDir = bStraight ? LastDir : Dirs[Random.RandRange(0, Dirs.Num() - 1)];
			const FLevelCell Next = LevelCells::GetNeighbor(Chain.Last(), LevelCells::FromIndex(LastDir));
			Chain.Add(Next);
			ChainSet.Add(Next);
		}
		return Chain;
	}

	bool IsConnected(const TArray<FLevelCell>& Cells)
	{
		if (Cells.IsEmpty())
		{
			return true;
		}
		const TSet<FLevelCell> All(Cells);
		TSet<FLevelCell> Seen{Cells[0]};
		TArray<FLevelCell> Open{Cells[0]};
		while (!Open.IsEmpty())
		{
			for (const FLevelCell& Neighbor : LevelCells::GetFaceNeighbors(Open.Pop()))
			{
				if (All.Contains(Neighbor) && !Seen.Contains(Neighbor))
				{
					Seen.Add(Neighbor);
					Open.Add(Neighbor);
				}
			}
		}
		return Seen.Num() == All.Num();
	}

	bool IsChain(const TArray<FLevelCell>& Cells)
	{
		const TSet<FLevelCell> All(Cells);
		int32 TouchingPairs = 0;
		for (const FLevelCell& Cell : Cells)
		{
			const int32 Touching = LevelRoomShapesImpl::CountTouching(Cell, All);
			// One neighbour behind, at most one ahead.
			if (Touching - 1 > 1 || Cell.Layer != Cells[0].Layer)
			{
				return false;
			}
			TouchingPairs += Touching;
		}
		return All.Num() == Cells.Num() && IsConnected(Cells) && TouchingPairs / 2 == FMath::Max(Cells.Num() - 1, 0);
	}

	bool IsColumn(const TArray<FLevelCell>& Cells)
	{
		TSet<int32> Layers;
		int32 Lowest = MAX_int32;
		for (const FLevelCell& Cell : Cells)
		{
			if (Cell.Hex != Cells[0].Hex)
			{
				return false;
			}
			Layers.Add(Cell.Layer);
			Lowest = FMath::Min(Lowest, Cell.Layer);
		}
		return !Cells.IsEmpty() && Layers.Num() == Cells.Num() && Layers.Contains(Lowest + Cells.Num() - 1);
	}

	bool HasFatCore(const TArray<FLevelCell>& Cells)
	{
		const TSet<FLevelCell> All(Cells);
		return Algo::AnyOf(Cells, [&All](const FLevelCell& Cell) { return LevelRoomShapesImpl::CountTouching(Cell, All) == HexFaces::Num; });
	}
}
