#include "LevelGen/Rooms/LevelRoomCover.h"

#include "Algo/AllOf.h"
#include "Algo/AnyOf.h"
#include "Algo/StableSort.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"

namespace LevelRoomCoverImpl
{
	constexpr int32 FaceCount = 6;

	ELevelCellDir NextFace(const ELevelCellDir Dir)
	{
		return LevelCells::FromIndex((static_cast<int32>(Dir) + 1) % FaceCount);
	}

	/** Door cells, rewards, mechanisms and puzzle trigger cells. */
	TSet<FLevelCell> GetForbidden(const FLevelRoomLayout& Layout)
	{
		TSet<FLevelCell> Forbidden;
		for (const FLevelDoor& Door : Layout.Doors)
		{
			Forbidden.Add(Door.Cell);
			Forbidden.Add(Door.GetOtherCell());
		}
		for (const FLevelRewardSpot& Reward : Layout.Rewards)
		{
			Forbidden.Add(Reward.Cell);
		}
		for (const FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
		{
			Forbidden.Add(Mechanism.Cell);
		}
		for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
		{
			for (const FLevelTriggerSlot& Slot : Puzzle.Triggers)
			{
				Forbidden.Add(Slot.Cell);
			}
		}
		return Forbidden;
	}

	/**
	 * Spots of Arena (kind still unset; Pillar marks a corner): slabs on faces between two of its cells, pillars at
	 * corners of three, each listed once (from its first cell in block order), none touching a forbidden cell.
	 */
	TArray<FLevelCoverSpot> GetCandidates(const FLevelRoomLayout& Layout, const int32 Arena, const TSet<FLevelCell>& Forbidden)
	{
		const TArray<FLevelCell>& Cells = Layout.Blocks[Arena].Cells;
		TArray<FLevelCoverSpot> Spots;
		for (int32 Index = 0; Index < Cells.Num(); ++Index)
		{
			for (int32 Face = 0; Face < FaceCount; ++Face)
			{
				for (const ELevelCoverKind Kind : {ELevelCoverKind::Full, ELevelCoverKind::Pillar})
				{
					const FLevelCoverSpot Spot{Cells[Index], LevelCells::FromIndex(Face), Kind};
					const TArray<FLevelCell> Touched = LevelRooms::GetCoverCells(Spot);
					const bool bInside = Algo::AllOf(Touched, [&](const FLevelCell& Cell)
					{
						return Layout.GetBlockAt(Cell) == Arena && Cells.IndexOfByKey(Cell) >= Index && !Forbidden.Contains(Cell);
					});
					if (bInside)
					{
						Spots.Add(Spot);
					}
				}
			}
		}
		return Spots;
	}

	/** Whether Arena's cells stay joined through faces without a slab. */
	bool IsWalkable(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		const TArray<FLevelCell>& Cells = Layout.Blocks[Arena].Cells;
		TSet<FLevelCell> Reached{Cells[0]};
		TArray<FLevelCell> Open{Cells[0]};
		while (!Open.IsEmpty())
		{
			const FLevelCell Cell = Open.Pop();
			for (int32 Face = 0; Face < FaceCount; ++Face)
			{
				const ELevelCellDir Dir = LevelCells::FromIndex(Face);
				const FLevelCell Next = LevelCells::GetNeighbor(Cell, Dir);
				if (Layout.GetBlockAt(Next) == Arena && !Reached.Contains(Next) && !LevelRooms::HasSlab(Layout, Cell, Dir))
				{
					Reached.Add(Next);
					Open.Add(Next);
				}
			}
		}
		return Reached.Num() == Cells.Num();
	}

	ELevelCoverKind RollKind(const FLevelCoverParams& Params, FRandomStream& Random)
	{
		const TPair<ELevelCoverKind, float> Weights[] = {
			{ELevelCoverKind::Full, Params.FullWeight}, {ELevelCoverKind::Half, Params.HalfWeight},
			{ELevelCoverKind::DestructibleFull, Params.DestructibleFullWeight},
			{ELevelCoverKind::DestructibleHalf, Params.DestructibleHalfWeight}, {ELevelCoverKind::Pillar, Params.PillarWeight}};
		float Total = 0.f;
		for (const TPair<ELevelCoverKind, float>& Weight : Weights)
		{
			Total += FMath::Max(0.f, Weight.Value);
		}
		float Roll = Random.FRand() * Total;
		for (const TPair<ELevelCoverKind, float>& Weight : Weights)
		{
			Roll -= FMath::Max(0.f, Weight.Value);
			if (Roll < 0.f)
			{
				return Weight.Key;
			}
		}
		return ELevelCoverKind::Half;
	}

	/** Tries to put a piece of Kind on the first fitting candidate; removes the used one. */
	bool TryPlace(FLevelRoomLayout& Layout, const int32 Arena, const ELevelCoverKind Kind, const int32 MaxPerCell,
		TArray<FLevelCoverSpot>& Candidates, TMap<FLevelCell, int32>& PerCell)
	{
		const bool bPillar = Kind == ELevelCoverKind::Pillar;
		for (int32 Index = 0; Index < Candidates.Num(); ++Index)
		{
			FLevelCoverSpot Spot = Candidates[Index];
			const TArray<FLevelCell> Touched = LevelRooms::GetCoverCells(Spot);
			const bool bFull = Algo::AnyOf(Touched, [&](const FLevelCell& Cell) { return PerCell.FindRef(Cell) >= MaxPerCell; });
			if (Spot.IsPillar() != bPillar || bFull)
			{
				continue;
			}
			Spot.Kind = Kind;
			Layout.Covers.Add(Spot);
			if (!bPillar && !IsWalkable(Layout, Arena))
			{
				Layout.Covers.Pop();
				continue;
			}
			Candidates.RemoveAt(Index);
			for (const FLevelCell& Cell : Touched)
			{
				PerCell.FindOrAdd(Cell)++;
			}
			return true;
		}
		return false;
	}

	/** Side faces of the spot's cells leading out of Arena: fewer = further from the walls. */
	int32 CountWalls(const FLevelRoomLayout& Layout, const FLevelCoverSpot& Spot, const int32 Arena)
	{
		int32 Walls = 0;
		for (const FLevelCell& Cell : LevelRooms::GetCoverCells(Spot))
		{
			for (int32 Face = 0; Face < FaceCount; ++Face)
			{
				Walls += Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face))) != Arena ? 1 : 0;
			}
		}
		return Walls;
	}

	void PlaceOnArena(FLevelRoomLayout& Layout, const int32 Arena, const FLevelCoverParams& Params, const TSet<FLevelCell>& Forbidden,
		FRandomStream& Random)
	{
		TArray<FLevelCoverSpot> Candidates = GetCandidates(Layout, Arena, Forbidden);
		for (int32 Index = Candidates.Num() - 1; Index > 0; --Index)
		{
			Candidates.Swap(Index, Random.RandRange(0, Index));
		}
		// Pillars towards the middle of the arena (R3): corners with fewer walls first; slabs keep their random order.
		Algo::StableSortBy(Candidates, [&Layout, Arena](const FLevelCoverSpot& Spot) { return Spot.IsPillar() ? CountWalls(Layout, Spot, Arena) : 0; });
		TMap<FLevelCell, int32> PerCell;
		const int32 Target = FMath::RoundToInt(Params.PerCell * Layout.Blocks[Arena].Cells.Num());
		for (int32 Placed = 0; Placed < Target; ++Placed)
		{
			TryPlace(Layout, Arena, RollKind(Params, Random), Params.MaxPerCell, Candidates, PerCell);
		}
	}
}

namespace LevelRooms
{
	void PlaceCover(FLevelRoomLayout& Layout, const FLevelCoverParams& Params)
	{
		Layout.Covers.Reset();
		if (Params.PerCell <= 0.f)
		{
			return;
		}
		FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomCover")))));
		const TSet<FLevelCell> Forbidden = LevelRoomCoverImpl::GetForbidden(Layout);
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			if (Layout.Blocks[Block].IsArena())
			{
				LevelRoomCoverImpl::PlaceOnArena(Layout, Block, Params, Forbidden, Random);
			}
		}
	}

	TArray<FLevelCell> GetCoverCells(const FLevelCoverSpot& Spot)
	{
		TArray<FLevelCell> Cells{Spot.Cell, LevelCells::GetNeighbor(Spot.Cell, Spot.Dir)};
		if (Spot.IsPillar())
		{
			Cells.Add(LevelCells::GetNeighbor(Spot.Cell, LevelRoomCoverImpl::NextFace(Spot.Dir)));
		}
		return Cells;
	}

	bool HasSlab(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		const FLevelCell Other = LevelCells::GetNeighbor(Cell, Dir);
		const ELevelCellDir Back = LevelCells::Opposite(Dir);
		return Layout.Covers.ContainsByPredicate([&](const FLevelCoverSpot& Spot)
		{
			return !Spot.IsPillar() && ((Spot.Cell == Cell && Spot.Dir == Dir) || (Spot.Cell == Other && Spot.Dir == Back));
		});
	}
}
