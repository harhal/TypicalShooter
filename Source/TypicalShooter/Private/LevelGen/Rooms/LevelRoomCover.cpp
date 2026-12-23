#include "LevelGen/Rooms/LevelRoomCover.h"

#include "Algo/StableSort.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelGen/Rooms/LevelRoomCoverArrangement.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"

namespace LevelRoomCoverImpl
{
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
		// A two layer arena's ramp stays free, both its ends (LevelGenerationRules A5).
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			for (const FLevelRamp& Ramp : Block.Ramps)
			{
				Forbidden.Add(Ramp.Cell);
				Forbidden.Add(LevelRooms::GetRampTop(Ramp));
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

	/** The inside of a corner open towards Cell's corner Corner (faces Corner and Corner + 1) opens on cells of Arena (R7). */
	bool IsOpenCorner(const FLevelRoomLayout& Layout, const int32 Arena, const FLevelCell& Cell, const int32 Corner)
	{
		return Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Corner))) == Arena
			&& Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(HexFaces::Wrap(Corner + 1)))) == Arena;
	}

	/**
	 * Spots of Arena (the kind marks the shape: Full a slab, Pillar, Corner), all inside one cell that is not forbidden
	 * (TileOccupancy R8): a pillar, slabs three ways through the middle, corners whose inside opens on the arena; a shape
	 * without weight is not listed.
	 */
	TArray<FLevelCoverSpot> GetCandidates(const FLevelRoomLayout& Layout, const int32 Arena, const TSet<FLevelCell>& Forbidden,
		const bool bSlabs, const bool bCorners)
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
			for (int32 Corner = 0; Corner < HexFaces::Num; ++Corner)
			{
				if (bCorners && IsOpenCorner(Layout, Arena, Cells[Index], Corner))
				{
					Spots.Add({Cells[Index], LevelCells::FromIndex(Corner), ELevelCoverKind::Corner});
				}
				if (bSlabs && Corner < HexFaces::Half)
				{
					Spots.Add({Cells[Index], LevelCells::FromIndex(Corner), ELevelCoverKind::Full});
				}
			}
		}
		return Spots;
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
		if (!Spot.IsPillar() && !LevelRooms::IsArenaWalkable(Layout, Placement.Arena, Placement.Occupancy->GetBlocked()))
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
		const bool bSlabs = Params.FullWeight > 0.f || Params.HalfWeight > 0.f || Params.DestructibleFullWeight > 0.f || Params.DestructibleHalfWeight > 0.f;
		Candidates = GetCandidates(Layout, Arena, Forbidden, bSlabs, Params.CornerWeight > 0.f);
		for (int32 Index = Candidates.Num() - 1; Index > 0; --Index)
		{
			Candidates.Swap(Index, Random.RandRange(0, Index));
		}
		const int32 Cells = Layout.Blocks[Arena].Cells.Num();
		const int32 Target = FMath::Max(FMath::RoundToInt(Params.PerCell * Cells), FMath::CeilToInt(Params.MinPerCell * Cells));
		// A core's Cover cells are part of the share (CoreEditor R2).
		int32 Taken = Occupancy.CountCover(Layout.Blocks[Arena].Cells);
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
		FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomCover);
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
		return {Spot.Cell};
	}

	TArray<int32> GetCoverWallCorners(const FLevelCoverSpot& Spot)
	{
		const int32 Dir = static_cast<int32>(Spot.Dir);
		if (Spot.IsPillar())
		{
			return {};
		}
		TArray<int32> Corners = Spot.IsCorner() ? TArray<int32>{HexFaces::Wrap(Dir - 1), HexFaces::Wrap(Dir + 1)}
			: TArray<int32>{Dir % HexFaces::Half, Dir % HexFaces::Half + HexFaces::Half};
		Corners.Sort();
		return Corners;
	}

	ELevelCellDir GetSlabFace(const FLevelCoverSpot& Spot)
	{
		// Corner Dir lies half a step past face Dir: the quarter turn ends on the last face before the opposite one.
		return LevelCells::Turn(Spot.Dir, HexFaces::Half - 1);
	}

	int32 GetCoverSideCount(const FLevelCoverSpot& Spot)
	{
		// Walls to as many corners as parts; without walls the cell stays whole.
		return FMath::Max(1, GetCoverWallCorners(Spot).Num());
	}

	int32 GetCoverSide(const FLevelCoverSpot& Spot, const int32 Face)
	{
		const TArray<int32> Walls = GetCoverWallCorners(Spot);
		if (Walls.IsEmpty())
		{
			return 0;
		}
		// Face F lies between corners F - 1 and F: on side 1 when both are on the walk from the first wall to the second.
		const int32 Corner = HexFaces::Wrap(Face - 1);
		return Corner >= Walls[0] && Corner < Walls[1] ? 1 : 0;
	}

	bool IsArenaWalkable(const FLevelRoomLayout& Layout, const int32 Arena, const TSet<FLevelCell>& Blocked)
	{
		const TArray<FLevelCell> Cells = Layout.Blocks[Arena].Cells.FilterByPredicate([&Blocked](const FLevelCell& Cell) { return !Blocked.Contains(Cell); });
		if (Cells.IsEmpty())
		{
			return true;
		}
		TMap<FLevelCell, const FLevelCoverSpot*> CoverAt;
		for (const FLevelCoverSpot& Spot : Layout.Covers)
		{
			CoverAt.Add(Spot.Cell, &Spot);
		}
		auto SideOf = [&CoverAt](const FLevelCell& Cell, const int32 Face)
		{
			const FLevelCoverSpot* const* Spot = CoverAt.Find(Cell);
			return Spot ? GetCoverSide(**Spot, Face) : 0;
		};
		int32 Parts = 0;
		for (const FLevelCell& Cell : Cells)
		{
			const FLevelCoverSpot* const* Spot = CoverAt.Find(Cell);
			Parts += Spot ? GetCoverSideCount(**Spot) : 1;
		}
		using FPart = TPair<FLevelCell, int32>;
		TSet<FPart> Reached{FPart(Cells[0], 0)};
		TArray<FPart> Open{FPart(Cells[0], 0)};
		auto Visit = [&Reached, &Open](const FPart& Part)
		{
			if (!Reached.Contains(Part))
			{
				Reached.Add(Part);
				Open.Add(Part);
			}
		};
		while (!Open.IsEmpty())
		{
			const FPart Part = Open.Pop();
			for (int32 Face = 0; Face < HexFaces::Num; ++Face)
			{
				const FLevelCell Next = LevelCells::GetNeighbor(Part.Key, LevelCells::FromIndex(Face));
				if (SideOf(Part.Key, Face) == Part.Value && Layout.GetBlockAt(Next) == Arena && !Blocked.Contains(Next))
				{
					Visit(FPart(Next, SideOf(Next, HexFaces::Wrap(Face + HexFaces::Half))));
				}
			}
			// Up or down a two layer arena's ramp (LevelGenerationRules A5); no cover on either end.
			for (const FLevelRamp& Ramp : Layout.Blocks[Arena].Ramps)
			{
				if (Ramp.Cell == Part.Key || GetRampTop(Ramp) == Part.Key)
				{
					Visit(FPart(Ramp.Cell == Part.Key ? GetRampTop(Ramp) : Ramp.Cell, 0));
				}
			}
		}
		return Reached.Num() == Parts;
	}
}
