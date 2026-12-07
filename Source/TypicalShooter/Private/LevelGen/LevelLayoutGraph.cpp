#include "LevelGen/LevelLayoutGraph.h"

#include "LevelGen/LevelLayoutPoints.h"
#include "LevelGen/LevelShapeParams.h"

namespace LevelLayoutGraph
{
	/** Neighbours of Tile inside the region and not yet in the maze, in face order. */
	TArray<FHhAxialCoord> FindUnvisitedNeighbors(const FHhAxialCoord& Tile, const TSet<FHhAxialCoord>& Region, const TSet<FHhAxialCoord>& Visited)
	{
		TArray<FHhAxialCoord> Result;
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			const FHhAxialCoord Neighbor = HexFaces::GetNeighbor(Tile, HexFaces::FromIndex(Index));
			if (Region.Contains(Neighbor) && !Visited.Contains(Neighbor))
			{
				Result.Add(Neighbor);
			}
		}
		return Result;
	}

	void GrowTree(FLevelGraph& Graph, const TSet<FHhAxialCoord>& Region, const FHhAxialCoord& Start, const float BranchChance, FRandomStream& Random)
	{
		TSet<FHhAxialCoord> Visited = {Start};
		TArray<FHhAxialCoord> Active = {Start};
		while (!Active.IsEmpty())
		{
			const int32 Index = Random.FRand() < BranchChance ? Random.RandRange(0, Active.Num() - 1) : Active.Num() - 1;
			const TArray<FHhAxialCoord> Candidates = FindUnvisitedNeighbors(Active[Index], Region, Visited);
			if (Candidates.IsEmpty())
			{
				Active.RemoveAt(Index);
				continue;
			}
			const FHhAxialCoord Next = Candidates[Random.RandRange(0, Candidates.Num() - 1)];
			Graph.Connect(Active[Index], Next);
			Visited.Add(Next);
			Active.Add(Next);
		}
	}

	/** Each closed adjacent pair once (faces Right, BottomRight, BottomLeft of every tile), in region order. */
	TArray<TPair<FHhAxialCoord, FHhAxialCoord>> FindClosedPairs(const FLevelGraph& Graph, const TArray<FHhAxialCoord>& Region)
	{
		TArray<TPair<FHhAxialCoord, FHhAxialCoord>> Pairs;
		for (const FHhAxialCoord& Tile : Region)
		{
			for (int32 Index = 0; Index < HexFaces::Num / 2; ++Index)
			{
				const EHexFace Face = HexFaces::FromIndex(Index);
				const FHhAxialCoord Neighbor = HexFaces::GetNeighbor(Tile, Face);
				if (Graph.Contains(Neighbor) && !Graph.HasPassage(Tile, Face))
				{
					Pairs.Emplace(Tile, Neighbor);
				}
			}
		}
		return Pairs;
	}

	void AddLoops(FLevelGraph& Graph, const TArray<FHhAxialCoord>& Region, const float LoopRatio, FRandomStream& Random)
	{
		TArray<TPair<FHhAxialCoord, FHhAxialCoord>> Pairs = FindClosedPairs(Graph, Region);
		const int32 Count = FMath::RoundToInt(FMath::Clamp(LoopRatio, 0.f, 1.f) * Pairs.Num());
		for (int32 Taken = 0; Taken < Count; ++Taken)
		{
			const int32 Index = Random.RandRange(Taken, Pairs.Num() - 1);
			Pairs.Swap(Taken, Index);
			Graph.Connect(Pairs[Taken].Key, Pairs[Taken].Value);
		}
	}
}

namespace LevelLayout
{
	FLevelGraph BuildGraph(const TArray<FHhAxialCoord>& Region, const FHhAxialCoord& Start, const FLevelShapeParams& Params, FRandomStream& Random)
	{
		FLevelGraph Graph;
		for (const FHhAxialCoord& Tile : Region)
		{
			Graph.AddTile(Tile);
		}
		if (Graph.Contains(Start))
		{
			LevelLayoutGraph::GrowTree(Graph, TSet<FHhAxialCoord>(Region), Start, Params.BranchChance, Random);
			LevelLayoutGraph::AddLoops(Graph, Region, Params.LoopRatio, Random);
		}
		return Graph;
	}

	void OpenGates(FLevelGraph& Graph, const FLevelPoints& Points)
	{
		Graph.OpenToOutside(Points.Entrance, Points.EntranceFace);
		for (int32 Index = 0; Index < Points.Exits.Num() && Index < Points.ExitFaces.Num(); ++Index)
		{
			Graph.OpenToOutside(Points.Exits[Index], Points.ExitFaces[Index]);
		}
	}

	TMap<FHhAxialCoord, int32> FindDistances(const FLevelGraph& Graph, const FHhAxialCoord& Start)
	{
		TMap<FHhAxialCoord, int32> Distances;
		if (!Graph.Contains(Start))
		{
			return Distances;
		}
		Distances.Add(Start, 0);
		TArray<FHhAxialCoord> Queue = {Start};
		for (int32 Head = 0; Head < Queue.Num(); ++Head)
		{
			const int32 Next = Distances[Queue[Head]] + 1;
			for (const FHhAxialCoord& Linked : Graph.GetLinkedTiles(Queue[Head]))
			{
				if (!Distances.Contains(Linked))
				{
					Distances.Add(Linked, Next);
					Queue.Add(Linked);
				}
			}
		}
		return Distances;
	}

	TSet<FHhAxialCoord> FindReachable(const FLevelGraph& Graph, const FHhAxialCoord& Start)
	{
		TSet<FHhAxialCoord> Reached;
		for (const TPair<FHhAxialCoord, int32>& Pair : FindDistances(Graph, Start))
		{
			Reached.Add(Pair.Key);
		}
		return Reached;
	}
}
