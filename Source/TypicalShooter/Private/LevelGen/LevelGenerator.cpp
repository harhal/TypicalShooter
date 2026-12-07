#include "LevelGen/LevelGenerator.h"

#include "TypicalShooter.h"
#include "LevelGen/LevelLayoutEdges.h"
#include "LevelGen/LevelLayoutGraph.h"
#include "LevelGen/LevelLayoutMarkers.h"
#include "LevelGen/LevelShapeParams.h"

namespace LevelGenerator
{
	/** One attempt with one seed; false if a step found no solution. */
	bool TryGenerate(const FLevelShapeParams& Params, const TArray<const ULevelTileTemplate*>& Templates, const int32 Seed, FLevelLayout& Layout)
	{
		Layout = FLevelLayout();
		Layout.Seed = Seed;
		FRandomStream Random(Seed);
		if (!LevelLayout::PickPoints(Params, Random, Layout.Points))
		{
			return false;
		}
		Layout.Graph = LevelLayout::BuildGraph(LevelLayout::MakeRegion(Params.Radius), Layout.Points.Entrance, Params, Random);
		LevelLayout::OpenGates(Layout.Graph, Layout.Points);
		Layout.Heights = LevelLayout::AssignHeights(Layout.Graph, Layout.Points.Entrance, Params, Random);
		FHhAxialCoord FailedTile;
		if (!LevelLayout::MatchTemplates(Layout.Graph, Layout.Heights, Templates, Random, Layout.Placements, FailedTile))
		{
			UE_LOG(LogTypicalShooter, Verbose, TEXT("Level seed %d: no template fits tile (%d, %d)"), Seed, FailedTile.CellCoord.X, FailedTile.CellCoord.Y);
			return false;
		}
		LevelLayout::BuildEdges(Layout);
		LevelLayout::PlaceMarkers(Layout, Params, Random);
		return true;
	}
}

namespace LevelLayout
{
	bool Generate(const FLevelShapeParams& Params, const TArray<const ULevelTileTemplate*>& Templates, const int32 Seed,
		const int32 MaxAttempts, FLevelLayout& OutLayout, int32* OutAttempts)
	{
		for (int32 Attempt = 0; Attempt < MaxAttempts; ++Attempt)
		{
			if (OutAttempts)
			{
				*OutAttempts = Attempt + 1;
			}
			if (LevelGenerator::TryGenerate(Params, Templates, Seed + Attempt, OutLayout))
			{
				return true;
			}
		}
		UE_LOG(LogTypicalShooter, Error, TEXT("Level generation failed: no layout for seeds %d..%d (radius %d, %d templates); see the template set validator"),
			Seed, Seed + MaxAttempts - 1, Params.Radius, Templates.Num());
		return false;
	}
}
