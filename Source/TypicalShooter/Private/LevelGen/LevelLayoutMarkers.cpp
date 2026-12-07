#include "LevelGen/LevelLayoutMarkers.h"

#include "LevelGen/LevelLayoutGraph.h"
#include "LevelGen/LevelShapeParams.h"

namespace LevelLayoutMarkers
{
	void Shuffle(TArray<FHhAxialCoord>& Tiles, FRandomStream& Random)
	{
		for (int32 Index = Tiles.Num() - 1; Index > 0; --Index)
		{
			Tiles.Swap(Index, Random.RandRange(0, Index));
		}
	}

	/** Walks back from Tile to the start, each step to the first linked tile one step closer. */
	void AddPathTo(const FLevelGraph& Graph, const TMap<FHhAxialCoord, int32>& Distances, FHhAxialCoord Tile, TArray<FHhAxialCoord>& Path)
	{
		const int32* Distance = Distances.Find(Tile);
		while (Distance && *Distance > 0)
		{
			Path.AddUnique(Tile);
			const int32 Closer = *Distance - 1;
			const TArray<FHhAxialCoord> Linked = Graph.GetLinkedTiles(Tile);
			const FHhAxialCoord* Next = Linked.FindByPredicate([&Distances, Closer](const FHhAxialCoord& Candidate)
			{
				return Distances.FindRef(Candidate, INDEX_NONE) == Closer;
			});
			if (!Next)
			{
				return;
			}
			Tile = *Next;
			Distance = Distances.Find(Tile);
		}
	}

	/** Off-path tiles, shuffled, dead ends first. */
	TArray<FHhAxialCoord> FindContainerCandidates(const FLevelLayout& Layout, FRandomStream& Random)
	{
		const TSet<FHhAxialCoord> Path(Layout.MainPath);
		TArray<FHhAxialCoord> DeadEnds, Others;
		for (const FHhAxialCoord& Tile : Layout.Graph.GetTiles())
		{
			if (!Path.Contains(Tile))
			{
				(Layout.Graph.GetLinkedTiles(Tile).Num() == 1 ? DeadEnds : Others).Add(Tile);
			}
		}
		Shuffle(DeadEnds, Random);
		Shuffle(Others, Random);
		DeadEnds.Append(Others);
		return DeadEnds;
	}

	/** Tiles far enough from the entrance that are not gates or containers, shuffled. */
	TArray<FHhAxialCoord> FindSpawnCandidates(const FLevelLayout& Layout, const int32 MinDistance, FRandomStream& Random)
	{
		const TMap<FHhAxialCoord, int32> Distances = LevelLayout::FindDistances(Layout.Graph, Layout.Points.Entrance);
		TArray<FHhAxialCoord> Candidates = Layout.Graph.GetTiles().FilterByPredicate([&](const FHhAxialCoord& Tile)
		{
			return Distances.FindRef(Tile, INDEX_NONE) >= MinDistance && Tile != Layout.Points.Entrance
				&& !Layout.Points.Exits.Contains(Tile) && !Layout.ContainerTiles.Contains(Tile);
		});
		Shuffle(Candidates, Random);
		return Candidates;
	}

	TArray<FHhAxialCoord> TakeFirst(const TArray<FHhAxialCoord>& Tiles, const int32 Count)
	{
		return TArray<FHhAxialCoord>(Tiles.GetData(), FMath::Clamp(Count, 0, Tiles.Num()));
	}
}

namespace LevelLayout
{
	TArray<FHhAxialCoord> FindMainPath(const FLevelLayout& Layout)
	{
		const TMap<FHhAxialCoord, int32> Distances = FindDistances(Layout.Graph, Layout.Points.Entrance);
		TArray<FHhAxialCoord> Path;
		if (Distances.Contains(Layout.Points.Entrance))
		{
			Path.Add(Layout.Points.Entrance);
		}
		for (const FHhAxialCoord& Exit : Layout.Points.Exits)
		{
			LevelLayoutMarkers::AddPathTo(Layout.Graph, Distances, Exit, Path);
		}
		return Path;
	}

	void PlaceMarkers(FLevelLayout& Layout, const FLevelShapeParams& Params, FRandomStream& Random)
	{
		using namespace LevelLayoutMarkers;
		Layout.MainPath = FindMainPath(Layout);
		Layout.ContainerTiles = TakeFirst(FindContainerCandidates(Layout, Random), Params.ContainerCount);
		Layout.SpawnTiles = TakeFirst(FindSpawnCandidates(Layout, Params.MinSpawnDistance, Random), Params.SpawnCount);
	}
}
