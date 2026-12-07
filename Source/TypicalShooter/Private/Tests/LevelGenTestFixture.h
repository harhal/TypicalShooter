// Shared helpers for level generation tests: tile templates built in code.

#pragma once

#include "CoreMinimal.h"
#include "Hex/HexFaces.h"
#include "LevelGen/LevelLayout.h"
#include "LevelGen/LevelLayoutEdges.h"
#include "LevelGen/LevelLayoutGraph.h"
#include "LevelGen/LevelShapeParams.h"
#include "LevelGen/LevelTileTemplate.h"

namespace LevelGenTest
{
	/** A template with passages only on Open faces (others are walls) and the given face height offsets. */
	inline ULevelTileTemplate* MakeTemplate(const FName Name, std::initializer_list<EHexFace> Open,
		std::initializer_list<TPair<EHexFace, int32>> Heights = {}, const float Weight = 1.f)
	{
		ULevelTileTemplate* Template = NewObject<ULevelTileTemplate>(GetTransientPackage(),
			MakeUniqueObjectName(GetTransientPackage(), ULevelTileTemplate::StaticClass(), Name));
		for (FLevelTileFace& Face : Template->Faces)
		{
			Face.bCanBePassage = false;
		}
		for (const EHexFace Face : Open)
		{
			Template->Faces[static_cast<int32>(Face)].bCanBePassage = true;
		}
		for (const TPair<EHexFace, int32>& Height : Heights)
		{
			Template->Faces[static_cast<int32>(Height.Key)].HeightOffset = Height.Value;
		}
		Template->Weight = Weight;
		return Template;
	}

	inline ULevelTileTemplate* MakeFlat(const FName Name = TEXT("Flat"))
	{
		return MakeTemplate(Name, {EHexFace::Right, EHexFace::BottomRight, EHexFace::BottomLeft, EHexFace::Left, EHexFace::TopLeft, EHexFace::TopRight});
	}

	inline ULevelTileTemplate* MakeCorridor() { return MakeTemplate(TEXT("Corridor"), {EHexFace::Right, EHexFace::Left}, {}, 3.f); }
	inline ULevelTileTemplate* MakeDeadEnd() { return MakeTemplate(TEXT("DeadEnd"), {EHexFace::Right}, {}, 3.f); }

	/** Straight ramp rising towards Right. */
	inline ULevelTileTemplate* MakeRamp() { return MakeTemplate(TEXT("Ramp"), {EHexFace::Right, EHexFace::Left}, {{EHexFace::Right, 1}}, 3.f); }

	/** Flat, Corridor, DeadEnd, Ramp. */
	inline TArray<const ULevelTileTemplate*> MakeTemplateSet() { return {MakeFlat(), MakeCorridor(), MakeDeadEnd(), MakeRamp()}; }

	/** A radius 5 level with three exits and three height levels. */
	inline FLevelShapeParams MakeShapeParams()
	{
		FLevelShapeParams Params;
		Params.Radius = 5;
		Params.ExitCount = 3;
		Params.MinExitDistance = 4;
		Params.MaxHeight = 2;
		Params.HeightChangeChance = 0.4f;
		return Params;
	}

	/** Generator steps 1-5 (points, maze, gates, heights, templates, edges); false if a step failed. */
	inline bool GenerateSteps(const int32 Seed, const FLevelShapeParams& Params, const TArray<const ULevelTileTemplate*>& Templates, FLevelLayout& Layout)
	{
		FRandomStream Random(Seed);
		if (!LevelLayout::PickPoints(Params, Random, Layout.Points))
		{
			return false;
		}
		Layout.Graph = LevelLayout::BuildGraph(LevelLayout::MakeRegion(Params.Radius), Layout.Points.Entrance, Params, Random);
		LevelLayout::OpenGates(Layout.Graph, Layout.Points);
		Layout.Heights = LevelLayout::AssignHeights(Layout.Graph, Layout.Points.Entrance, Params, Random);
		FHhAxialCoord Failed;
		if (!LevelLayout::MatchTemplates(Layout.Graph, Layout.Heights, Templates, Random, Layout.Placements, Failed))
		{
			return false;
		}
		LevelLayout::BuildEdges(Layout);
		return true;
	}
}
