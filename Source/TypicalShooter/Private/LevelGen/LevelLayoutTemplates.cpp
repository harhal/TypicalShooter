#include "LevelGen/LevelLayoutTemplates.h"

#include "LevelGen/LevelGraph.h"
#include "LevelGen/LevelTileTemplate.h"

namespace LevelLayoutTemplates
{
	struct FCandidate
	{
		FLevelTilePlacement Placement;
		int32 Score = 0;
	};

	/** What a tile has to fit: its level, passages and the already placed tiles. */
	struct FTileContext
	{
		const FLevelGraph& Graph;
		const FLevelHeights& Heights;
		const FLevelPlacements& Placed;
		FHhAxialCoord Tile;
	};

	/** Floor of the neighbour behind Face: its placed face, or a flat floor at its level if not placed yet. */
	int32 GetNeighborFloor(const FTileContext& Context, const EHexFace Face)
	{
		const FHhAxialCoord Neighbor = HexFaces::GetNeighbor(Context.Tile, Face);
		const int32 Level = Context.Heights.FindRef(Neighbor);
		const FLevelTilePlacement* Placement = Context.Placed.Find(Neighbor);
		return Placement ? LevelLayout::GetFloorHeight(*Placement, Level, HexFaces::Opposite(Face)) : Level;
	}

	/** Score of a fitting placement (2 per passage level with the neighbour, +1 for exact passages); INDEX_NONE if it does not fit. */
	int32 ScorePlacement(const FTileContext& Context, const FLevelTilePlacement& Placement)
	{
		const int32 Passages = Context.Graph.GetPassageMask(Context.Tile);
		const int32 Possible = Placement.Template->GetPassageMask(Placement.Rotation);
		if (!Placement.Template->IsRotationAllowed(Placement.Rotation) || (Passages & ~Possible) != 0)
		{
			return INDEX_NONE;
		}
		const int32 Level = Context.Heights.FindRef(Context.Tile);
		int32 Score = Possible == Passages ? 1 : 0;
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			const EHexFace Face = HexFaces::FromIndex(Index);
			if (!HexFaces::IsOpen(Passages, Face))
			{
				continue;
			}
			if (!Context.Graph.Contains(HexFaces::GetNeighbor(Context.Tile, Face)))
			{
				Score += 2; // a gate to the outside: any floor height fits
				continue;
			}
			const int32 Step = FMath::Abs(LevelLayout::GetFloorHeight(Placement, Level, Face) - GetNeighborFloor(Context, Face));
			if (Step > 1)
			{
				return INDEX_NONE;
			}
			Score += Step == 0 ? 2 : 0;
		}
		return Score;
	}

	/** Fitting placements with the best score. */
	TArray<FCandidate> FindBestCandidates(const FTileContext& Context, const TArray<const ULevelTileTemplate*>& Templates)
	{
		TArray<FCandidate> Best;
		for (const ULevelTileTemplate* Template : Templates)
		{
			for (int32 Rotation = 0; Template && Rotation < HexFaces::Num; ++Rotation)
			{
				const FLevelTilePlacement Placement{Template, Rotation};
				const int32 Score = ScorePlacement(Context, Placement);
				if (Score == INDEX_NONE || (!Best.IsEmpty() && Score < Best[0].Score))
				{
					continue;
				}
				if (!Best.IsEmpty() && Score > Best[0].Score)
				{
					Best.Reset();
				}
				Best.Add({Placement, Score});
			}
		}
		return Best;
	}

	/** Weighted pick; a template's weight is shared among its fitting rotations, so symmetric templates are not favoured. */
	const FCandidate& PickWeighted(const TArray<FCandidate>& Candidates, FRandomStream& Random)
	{
		TMap<const ULevelTileTemplate*, int32> Rotations;
		for (const FCandidate& Candidate : Candidates)
		{
			++Rotations.FindOrAdd(Candidate.Placement.Template);
		}
		auto WeightOf = [&Rotations](const FCandidate& Candidate)
		{
			return FMath::Max(Candidate.Placement.Template->Weight, 0.f) / Rotations[Candidate.Placement.Template];
		};
		float Total = 0.f;
		for (const FCandidate& Candidate : Candidates)
		{
			Total += WeightOf(Candidate);
		}
		if (Total <= 0.f)
		{
			return Candidates[Random.RandRange(0, Candidates.Num() - 1)];
		}
		float Roll = Random.FRand() * Total;
		for (const FCandidate& Candidate : Candidates)
		{
			Roll -= WeightOf(Candidate);
			if (Roll < 0.f)
			{
				return Candidate;
			}
		}
		return Candidates.Last();
	}
}

namespace LevelLayout
{
	int32 GetFloorHeight(const FLevelTilePlacement& Placement, const int32 Level, const EHexFace Face)
	{
		return Level + (Placement.Template ? Placement.Template->GetFaceHeight(Face, Placement.Rotation) : 0);
	}

	bool MatchTemplates(const FLevelGraph& Graph, const FLevelHeights& Heights, const TArray<const ULevelTileTemplate*>& Templates,
		FRandomStream& Random, FLevelPlacements& OutPlacements, FHhAxialCoord& OutFailedTile)
	{
		using namespace LevelLayoutTemplates;
		OutPlacements.Reset();
		for (const FHhAxialCoord& Tile : Graph.GetTiles())
		{
			const TArray<FCandidate> Candidates = FindBestCandidates({Graph, Heights, OutPlacements, Tile}, Templates);
			if (Candidates.IsEmpty())
			{
				OutFailedTile = Tile;
				return false;
			}
			OutPlacements.Add(Tile, PickWeighted(Candidates, Random).Placement);
		}
		return true;
	}
}
