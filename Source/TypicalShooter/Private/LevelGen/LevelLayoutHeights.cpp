#include "LevelGen/LevelLayoutHeights.h"

#include "LevelGen/LevelGraph.h"
#include "LevelGen/LevelShapeParams.h"

namespace LevelLayoutHeights
{
	/** Parent's level, one step up or down with ChangeChance; at a bound the step goes the other way. */
	int32 RollChildHeight(const int32 Parent, const FLevelShapeParams& Params, FRandomStream& Random)
	{
		if (Params.MaxHeight <= 0 || Random.FRand() >= Params.HeightChangeChance)
		{
			return Parent;
		}
		int32 Step = Random.FRand() < 0.5f ? -1 : 1;
		if (Parent + Step < 0 || Parent + Step > Params.MaxHeight)
		{
			Step = -Step;
		}
		return Parent + Step;
	}

	/** Breadth-first from Start, so every tile's level is within one step of the tile it was reached from. */
	void SpreadHeights(const FLevelGraph& Graph, const FHhAxialCoord& Start, const FLevelShapeParams& Params, FRandomStream& Random, FLevelHeights& Heights)
	{
		Heights.Add(Start, Params.MaxHeight > 0 ? Random.RandRange(0, Params.MaxHeight) : 0);
		TArray<FHhAxialCoord> Queue = {Start};
		for (int32 Head = 0; Head < Queue.Num(); ++Head)
		{
			const int32 Parent = Heights[Queue[Head]];
			for (const FHhAxialCoord& Linked : Graph.GetLinkedTiles(Queue[Head]))
			{
				if (!Heights.Contains(Linked))
				{
					Heights.Add(Linked, RollChildHeight(Parent, Params, Random));
					Queue.Add(Linked);
				}
			}
		}
	}

	/** Closes passages more than one step tall; none of them is a breadth-first tree edge, so reachability holds. */
	void CloseSteepPassages(FLevelGraph& Graph, const FLevelHeights& Heights)
	{
		for (const FHhAxialCoord& Tile : Graph.GetTiles())
		{
			for (const FHhAxialCoord& Linked : Graph.GetLinkedTiles(Tile))
			{
				if (FMath::Abs(Heights.FindRef(Linked) - Heights.FindRef(Tile)) > 1)
				{
					Graph.Disconnect(Tile, Linked);
				}
			}
		}
	}
}

namespace LevelLayout
{
	FLevelHeights AssignHeights(FLevelGraph& Graph, const FHhAxialCoord& Start, const FLevelShapeParams& Params, FRandomStream& Random)
	{
		FLevelHeights Heights;
		if (!Graph.Contains(Start))
		{
			return Heights;
		}
		LevelLayoutHeights::SpreadHeights(Graph, Start, Params, Random, Heights);
		for (const FHhAxialCoord& Tile : Graph.GetTiles())
		{
			Heights.FindOrAdd(Tile, 0); // tiles cut off from Start (not produced by BuildGraph) stay at the bottom
		}
		LevelLayoutHeights::CloseSteepPassages(Graph, Heights);
		return Heights;
	}
}
