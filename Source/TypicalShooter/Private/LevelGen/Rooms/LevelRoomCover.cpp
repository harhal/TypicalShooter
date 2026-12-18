#include "LevelGen/Rooms/LevelRoomCover.h"

#include "Algo/StableSort.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelGen/Rooms/LevelRoomCoverArrangement.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"

namespace LevelRoomCoverImpl
{
	constexpr int32 FaceCount = 6;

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
		// A two layer arena's ramp stays free (LevelGenerationRules A5).
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			for (const FLevelRamp& Ramp : Block.Ramps)
			{
				Forbidden.Add(Ramp.Cell);
			}
		}
		return Forbidden;
	}

	/** The shape of a kind: what spots it stands on. */
	enum class ECoverShape : uint8 { Slab, Pillar, Corner };

	ECoverShape GetShape(const ELevelCoverKind Kind)
	{
		return Kind == ELevelCoverKind::Pillar ? ECoverShape::Pillar : Kind == ELevelCoverKind::Corner ? ECoverShape::Corner : ECoverShape::Slab;
	}

	/** Both faces of Cell's corner Corner (faces Corner and Corner + 1) open on cells of Arena: not against a wall (R7). */
	bool IsOpenCorner(const FLevelRoomLayout& Layout, const int32 Arena, const FLevelCell& Cell, const int32 Corner)
	{
		return Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Corner))) == Arena
			&& Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex((Corner + 1) % FaceCount))) == Arena;
	}

	/**
	 * Spots of Arena (the kind marks the shape: Full a slab, Pillar, Corner): a pillar in every cell, corners (with a weight)
	 * where both their faces open on the arena, slabs on faces between two of its cells (each listed once, from its first cell in
	 * block order), none touching a forbidden cell.
	 */
	TArray<FLevelCoverSpot> GetCandidates(const FLevelRoomLayout& Layout, const int32 Arena, const TSet<FLevelCell>& Forbidden,
		const bool bCorners)
	{
		const TArray<FLevelCell>& Cells = Layout.Blocks[Arena].Cells;
		TArray<FLevelCoverSpot> Spots;
		for (int32 Index = 0; Index < Cells.Num(); ++Index)
		{
			if (Forbidden.Contains(Cells[Index]))
			{
				continue;
			}
			Spots.Add({Cells[Index], ELevelCellDir::Right, ELevelCoverKind::Pillar});
			for (int32 Face = 0; Face < FaceCount; ++Face)
			{
				if (bCorners && IsOpenCorner(Layout, Arena, Cells[Index], Face))
				{
					Spots.Add({Cells[Index], LevelCells::FromIndex(Face), ELevelCoverKind::Corner});
				}
				const FLevelCell Other = LevelCells::GetNeighbor(Cells[Index], LevelCells::FromIndex(Face));
				if (Layout.GetBlockAt(Other) == Arena && Cells.IndexOfByKey(Other) > Index && !Forbidden.Contains(Other))
				{
					Spots.Add({Cells[Index], LevelCells::FromIndex(Face), ELevelCoverKind::Full});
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
			// Up a two layer arena's ramp onto its terrace (LevelGenerationRules A5).
			for (const FLevelRamp& Ramp : Layout.Blocks[Arena].Ramps)
			{
				const FLevelCell Top = LevelRooms::GetRampTop(Ramp);
				if (Ramp.Cell == Cell && !Reached.Contains(Top))
				{
					Reached.Add(Top);
					Open.Add(Top);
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
			{ELevelCoverKind::DestructibleHalf, Params.DestructibleHalfWeight}, {ELevelCoverKind::Pillar, Params.PillarWeight},
			{ELevelCoverKind::Corner, Params.CornerWeight}};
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
			{ELevelCoverKind::DestructibleHalf, Params.DestructibleHalfWeight}, {ELevelCoverKind::Pillar, Params.PillarWeight},
			{ELevelCoverKind::Corner, Params.CornerWeight}};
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

	/** One arena's placement: its candidates, the cells tiles took (TileOccupancy R3), its frame for weighing slabs. */
	struct FArenaPlacement
	{
		int32 Arena = INDEX_NONE;
		TArray<FLevelCoverSpot> Candidates;
		FLevelCellOccupancy* Occupancy = nullptr;
		FLevelCoverArenaFrame Frame;
		/** The arena's pieces so far: chains grow from them (D8). */
		TArray<FLevelCoverSpot> Placed;
	};

	/** Puts Spot as Kind unless it cuts the arena apart; updates the placement. */
	bool TryCommit(FLevelRoomLayout& Layout, FArenaPlacement& Placement, const int32 Index, const ELevelCoverKind Kind)
	{
		FLevelCoverSpot Spot = Placement.Candidates[Index];
		Spot.Kind = Kind;
		Layout.Covers.Add(Spot);
		if (!Spot.IsSingleCell() && !IsWalkable(Layout, Placement.Arena))
		{
			Layout.Covers.Pop();
			return false;
		}
		Placement.Candidates.RemoveAt(Index);
		Placement.Occupancy->Claim(LevelRooms::GetCoverCells(Spot), Spot.IsPillar() ? ELevelTileRole::Pillar : ELevelTileRole::Cover);
		Placement.Placed.Add(Spot);
		return true;
	}

	/** Tries to put a piece of Kind on a fitting spot picked by the arrangement weights (D8). Removes the used candidate. */
	bool TryPlace(FLevelRoomLayout& Layout, FArenaPlacement& Placement, const ELevelCoverKind Kind, const FLevelCoverParams& Params,
		FRandomStream& Random)
	{
		TArray<int32> Fitting;
		TArray<double> Weights;
		for (int32 Index = 0; Index < Placement.Candidates.Num(); ++Index)
		{
			const FLevelCoverSpot& Spot = Placement.Candidates[Index];
			if (GetShape(Spot.Kind) == GetShape(Kind) && Placement.Occupancy->AreFree(LevelRooms::GetCoverCells(Spot)))
			{
				Fitting.Add(Index);
				Weights.Add(LevelCoverArrangement::GetWeight(Placement.Frame, Spot, Placement.Placed, Params));
			}
		}
		while (!Fitting.IsEmpty())
		{
			const int32 Index = PickWeighted(Fitting, Weights, Random);
			if (TryCommit(Layout, Placement, Index, Kind))
			{
				return true;
			}
		}
		return false;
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
		FLevelCellOccupancy& Occupancy, FRandomStream& Random)
	{
		FArenaPlacement Placement;
		Placement.Arena = Arena;
		Placement.Occupancy = &Occupancy;
		Placement.Frame = LevelCoverArrangement::MakeFrame(Layout, Arena);
		TArray<FLevelCoverSpot>& Candidates = Placement.Candidates;
		Candidates = GetCandidates(Layout, Arena, Forbidden, Params.CornerWeight > 0.f);
		for (int32 Index = Candidates.Num() - 1; Index > 0; --Index)
		{
			Candidates.Swap(Index, Random.RandRange(0, Index));
		}
		const int32 Cells = Layout.Blocks[Arena].Cells.Num();
		const int32 Target = FMath::Max(FMath::RoundToInt(Params.PerCell * Cells), FMath::CeilToInt(Params.MinPerCell * Cells));
		int32 Taken = 0;
		while (Taken < Target)
		{
			// Every attempt rolls a kind: the stream does not depend on how many fit.
			if (!PlaceAny(Layout, Placement, Params, RollKind(Params, Random), Random))
			{
				break;
			}
			Taken += LevelRooms::GetCoverCells(Placement.Placed.Last()).Num();
		}
	}
}

namespace LevelRooms
{
	void PlaceCover(FLevelRoomLayout& Layout, const FLevelCoverParams& Params)
	{
		FLevelCellOccupancy Occupancy = LevelCellOccupancy::ClaimStructure(Layout);
		PlaceCover(Layout, Params, Occupancy);
	}

	void PlaceCover(FLevelRoomLayout& Layout, const FLevelCoverParams& Params, FLevelCellOccupancy& Occupancy)
	{
		Layout.Covers.Reset();
		if (Params.PerCell <= 0.f)
		{
			return;
		}
		FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, TEXT("LevelRoomCover"));
		const TSet<FLevelCell> Forbidden = LevelRoomCoverImpl::GetForbidden(Layout);
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			if (Layout.Blocks[Block].IsArena())
			{
				LevelRoomCoverImpl::PlaceOnArena(Layout, Block, Params, Forbidden, Occupancy, Random);
			}
		}
	}

	TArray<FLevelCell> GetCoverCells(const FLevelCoverSpot& Spot)
	{
		if (Spot.IsSingleCell())
		{
			return {Spot.Cell};
		}
		return {Spot.Cell, LevelCells::GetNeighbor(Spot.Cell, Spot.Dir)};
	}

	bool HasSlab(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		const FLevelCell Other = LevelCells::GetNeighbor(Cell, Dir);
		const ELevelCellDir Back = LevelCells::Opposite(Dir);
		return Layout.Covers.ContainsByPredicate([&](const FLevelCoverSpot& Spot)
		{
			return !Spot.IsSingleCell() && ((Spot.Cell == Cell && Spot.Dir == Dir) || (Spot.Cell == Other && Spot.Dir == Back));
		});
	}
}
