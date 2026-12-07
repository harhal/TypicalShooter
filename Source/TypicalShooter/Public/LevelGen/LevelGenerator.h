// The whole level generator: steps 1-6 with retries on the next seeds (LevelGeneration R5, R9).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelLayout.h"

class ULevelTileTemplate;
struct FLevelShapeParams;

namespace LevelLayout
{
	/**
	 * Generates a layout: points, maze, gates, heights, templates, edges, markers. Attempt K uses seed Seed + K; a step
	 * that fails (no points fit, no template fits) moves to the next attempt. OutLayout.Seed = the seed that worked.
	 * After MaxAttempts failures logs an error and returns false. OutAttempts (optional) = attempts made.
	 */
	TYPICALSHOOTER_API bool Generate(const FLevelShapeParams& Params, const TArray<const ULevelTileTemplate*>& Templates,
		int32 Seed, int32 MaxAttempts, FLevelLayout& OutLayout, int32* OutAttempts = nullptr);
}
