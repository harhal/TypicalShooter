#include "LevelGen/Rooms/LevelRoomCover.h"

#include "Algo/AllOf.h"
#include "Algo/AnyOf.h"
#include "Algo/StableSort.h"
#include "LevelGen/Rooms/LevelRoomCoverArrangement.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"

namespace LevelRoomCoverImpl
{
	constexpr int32 FaceCount = 6;

	ELevelCellDir NextFace(const ELevelCellDir Dir)
	{
		return LevelCells::FromIndex((static_cast<int32>(Dir) + 1) % FaceCount);
	}

	/** Cells where a puzzle trigger hangs on the wall: no pillar stands in front of it, slabs on the inner faces may. */
	TSet<FLevelCell> GetTriggerCells(const FLevelRoomLayout& Layout)
	{
		TSet<FLevelCell> Cells;
		for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
		{
			for (const FLevelTriggerSlot& Slot : Puzzle.Triggers)
			{
				Cells.Add(Slot.Cell);
			}
		}
		return Cells;
	}

	/** Door cells, rewards and mechanisms. */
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
		return Forbidden;
	}

	/**
	 * Spots of Arena (kind still unset; Pillar marks a pillar spot): slabs on faces between two of its cells, pillars at
	 * corners of three and in the middle of every cell (D7), each listed once (from its first cell in block order), none
	 * touching a forbidden cell and no pillar touching a trigger cell.
	 */
	TArray<FLevelCoverSpot> GetCandidates(const FLevelRoomLayout& Layout, const int32 Arena, const TSet<FLevelCell>& Forbidden,
		const TSet<FLevelCell>& TriggerCells)
	{
		const TArray<FLevelCell>& Cells = Layout.Blocks[Arena].Cells;
		TArray<FLevelCoverSpot> Spots;
		for (int32 Index = 0; Index < Cells.Num(); ++Index)
		{
			if (!Forbidden.Contains(Cells[Index]) && !TriggerCells.Contains(Cells[Index]))
			{
				FLevelCoverSpot Centre{Cells[Index], ELevelCellDir::Right, ELevelCoverKind::Pillar};
				Centre.bCentre = true;
				Spots.Add(Centre);
			}
			for (int32 Face = 0; Face < FaceCount; ++Face)
			{
				for (const ELevelCoverKind Kind : {ELevelCoverKind::Full, ELevelCoverKind::Pillar})
				{
					const FLevelCoverSpot Spot{Cells[Index], LevelCells::FromIndex(Face), Kind};
					const TArray<FLevelCell> Touched = LevelRooms::GetCoverCells(Spot);
					const bool bInside = Algo::AllOf(Touched, [&](const FLevelCell& Cell)
					{
						return Layout.GetBlockAt(Cell) == Arena && Cells.IndexOfByKey(Cell) >= Index && !Forbidden.Contains(Cell)
							&& (Kind != ELevelCoverKind::Pillar || !TriggerCells.Contains(Cell));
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

	/** The kinds to try after a rolled one without room: the others, heaviest first. */
	TArray<ELevelCoverKind> GetFallbackKinds(const FLevelCoverParams& Params, const ELevelCoverKind Rolled)
	{
		TArray<TPair<ELevelCoverKind, float>> Weights = {
			{ELevelCoverKind::Full, Params.FullWeight}, {ELevelCoverKind::Half, Params.HalfWeight},
			{ELevelCoverKind::DestructibleFull, Params.DestructibleFullWeight},
			{ELevelCoverKind::DestructibleHalf, Params.DestructibleHalfWeight}, {ELevelCoverKind::Pillar, Params.PillarWeight}};
		Algo::StableSortBy(Weights, [](const TPair<ELevelCoverKind, float>& Weight) { return -Weight.Value; });
		TArray<ELevelCoverKind> Kinds;
		for (const TPair<ELevelCoverKind, float>& Weight : Weights)
		{
			if (Weight.Key != Rolled && Weight.Value > 0.f)
			{
				Kinds.Add(Weight.Key);
			}
		}
		return Kinds;
	}

	/** Picks an index of Indices by the weights (same length); removes it from both. */
	int32 PickWeighted(TArray<int32>& Indices, TArray<double>& Weights, FRandomStream& Random)
	{
		double Total = 0.0;
		for (const double Weight : Weights)
		{
			Total += Weight;
		}
		double Roll = Random.FRand() * Total;
		int32 Picked = Indices.Num() - 1;
		for (int32 Index = 0; Index < Indices.Num(); ++Index)
		{
			Roll -= Weights[Index];
			if (Roll < 0.0)
			{
				Picked = Index;
				break;
			}
		}
		const int32 Result = Indices[Picked];
		Indices.RemoveAt(Picked);
		Weights.RemoveAt(Picked);
		return Result;
	}

	/** One arena's placement: its candidates, how full its cells are, its frame for weighing slabs. */
	struct FArenaPlacement
	{
		int32 Arena = INDEX_NONE;
		TArray<FLevelCoverSpot> Candidates;
		TMap<FLevelCell, int32> PerCell;
		FLevelCoverArenaFrame Frame;
		TArray<FLevelCoverSpot> Slabs;
	};

	/** Puts Spot as Kind unless it cuts the arena apart; updates the placement. */
	bool TryCommit(FLevelRoomLayout& Layout, FArenaPlacement& Placement, const int32 Index, const ELevelCoverKind Kind)
	{
		FLevelCoverSpot Spot = Placement.Candidates[Index];
		Spot.Kind = Kind;
		Layout.Covers.Add(Spot);
		if (!Spot.IsPillar() && !IsWalkable(Layout, Placement.Arena))
		{
			Layout.Covers.Pop();
			return false;
		}
		Placement.Candidates.RemoveAt(Index);
		for (const FLevelCell& Cell : LevelRooms::GetCoverCells(Spot))
		{
			Placement.PerCell.FindOrAdd(Cell)++;
		}
		if (!Spot.IsPillar())
		{
			Placement.Slabs.Add(Spot);
		}
		return true;
	}

	/**
	 * Tries to put a piece of Kind: a pillar on the first fitting spot (they are sorted), a slab on a fitting spot picked
	 * by the arrangement weights (D8). Removes the used candidate.
	 */
	bool TryPlace(FLevelRoomLayout& Layout, FArenaPlacement& Placement, const ELevelCoverKind Kind, const FLevelCoverParams& Params,
		FRandomStream& Random)
	{
		const bool bPillar = Kind == ELevelCoverKind::Pillar;
		TArray<int32> Fitting;
		TArray<double> Weights;
		for (int32 Index = 0; Index < Placement.Candidates.Num(); ++Index)
		{
			const FLevelCoverSpot& Spot = Placement.Candidates[Index];
			const bool bFull = Algo::AnyOf(LevelRooms::GetCoverCells(Spot), [&](const FLevelCell& Cell) { return Placement.PerCell.FindRef(Cell) >= Params.MaxPerCell; });
			if (Spot.IsPillar() == bPillar && !bFull)
			{
				Fitting.Add(Index);
				Weights.Add(bPillar ? 1.0 : LevelCoverArrangement::GetSlabWeight(Placement.Frame, Spot, Placement.Slabs, Params));
			}
		}
		while (!Fitting.IsEmpty())
		{
			const int32 Index = bPillar ? Fitting[0] : PickWeighted(Fitting, Weights, Random);
			if (bPillar)
			{
				Fitting.RemoveAt(0);
				Weights.RemoveAt(0);
			}
			if (TryCommit(Layout, Placement, Index, Kind))
			{
				return true;
			}
		}
		return false;
	}

	/** Side faces of the spot's cells leading out of Arena, per cell: fewer = further from the walls. */
	double CountWalls(const FLevelRoomLayout& Layout, const FLevelCoverSpot& Spot, const int32 Arena)
	{
		int32 Walls = 0;
		const TArray<FLevelCell> Cells = LevelRooms::GetCoverCells(Spot);
		for (const FLevelCell& Cell : Cells)
		{
			for (int32 Face = 0; Face < FaceCount; ++Face)
			{
				Walls += Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face))) != Arena ? 1 : 0;
			}
		}
		return static_cast<double>(Walls) / Cells.Num();
	}

	/** The rolled kind, else any other with room; false when nothing fits any more. */
	bool PlaceAny(FLevelRoomLayout& Layout, FArenaPlacement& Placement, const FLevelCoverParams& Params, const ELevelCoverKind Rolled,
		FRandomStream& Random)
	{
		if (TryPlace(Layout, Placement, Rolled, Params, Random))
		{
			return true;
		}
		for (const ELevelCoverKind Kind : GetFallbackKinds(Params, Rolled))
		{
			if (TryPlace(Layout, Placement, Kind, Params, Random))
			{
				return true;
			}
		}
		return false;
	}

	void PlaceOnArena(FLevelRoomLayout& Layout, const int32 Arena, const FLevelCoverParams& Params, const TSet<FLevelCell>& Forbidden,
		const TSet<FLevelCell>& TriggerCells, FRandomStream& Random)
	{
		FArenaPlacement Placement;
		Placement.Arena = Arena;
		Placement.Frame = LevelCoverArrangement::MakeFrame(Layout, Arena);
		TArray<FLevelCoverSpot>& Candidates = Placement.Candidates;
		Candidates = GetCandidates(Layout, Arena, Forbidden, TriggerCells);
		for (int32 Index = Candidates.Num() - 1; Index > 0; --Index)
		{
			Candidates.Swap(Index, Random.RandRange(0, Index));
		}
		// Pillars towards the middle of the arena (R3): corners first, then the middles of cells (D7), each with fewer walls
		// first; slabs are picked by the arrangement weights (D8).
		Algo::StableSortBy(Candidates, [&Layout, Arena](const FLevelCoverSpot& Spot)
		{
			return Spot.IsPillar() ? (Spot.bCentre ? 100.0 : 0.0) + CountWalls(Layout, Spot, Arena) : 0.0;
		});
		const int32 Cells = Layout.Blocks[Arena].Cells.Num();
		const int32 Target = FMath::Max(FMath::RoundToInt(Params.PerCell * Cells), FMath::CeilToInt(Params.MinPerCell * Cells));
		for (int32 Placed = 0; Placed < Target; ++Placed)
		{
			// Every attempt rolls a kind: the stream does not depend on how many fit.
			if (!PlaceAny(Layout, Placement, Params, RollKind(Params, Random), Random))
			{
				break;
			}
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
		const TSet<FLevelCell> TriggerCells = LevelRoomCoverImpl::GetTriggerCells(Layout);
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			if (Layout.Blocks[Block].IsArena())
			{
				LevelRoomCoverImpl::PlaceOnArena(Layout, Block, Params, Forbidden, TriggerCells, Random);
			}
		}
	}

	TArray<FLevelCell> GetCoverCells(const FLevelCoverSpot& Spot)
	{
		if (Spot.bCentre)
		{
			return {Spot.Cell};
		}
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
