// Pure helpers over a run definition (Run R1, R3).

#pragma once

#include "CoreMinimal.h"

class ULevelBiome;
class UStoryChapter;
class URunDefinition;
struct FRunLevel;

namespace RunLevels
{
	/** Human-readable problems of the run; empty = usable. */
	TYPICALSHOOTER_API TArray<FString> Validate(const URunDefinition& Run);

	/** The run's level Index (a valid one) as played in Chapter: without the biomes of later chapters, the last level with the
	 *  chapter's boss (ChapterEnding R2, R6a). */
	TYPICALSHOOTER_API FRunLevel ForChapter(const URunDefinition& Run, int32 Index, const UStoryChapter* Chapter);

	/**
	 * Count biomes of Level by weight, distinct while the level has enough of them, then repeating
	 * (the pool refills). Entries without a biome or with a non-positive weight never win.
	 */
	TYPICALSHOOTER_API TArray<const ULevelBiome*> PickBiomes(const FRunLevel& Level, int32 Count, FRandomStream& Stream);

	/**
	 * Count slots, one per exit (the main exit first): distinct biomes of Level by weight, none of Visited (RunBiomes R9);
	 * slots left when they run out are null (a broken lift).
	 */
	TYPICALSHOOTER_API TArray<const ULevelBiome*> PickUnvisited(const FRunLevel& Level, int32 Count, const TArray<const ULevelBiome*>& Visited,
		FRandomStream& Stream);

	/** The first run level's biome for RunSeed, by weight (GameLoop R10); nullptr if First has none. */
	TYPICALSHOOTER_API const ULevelBiome* PickFirstBiome(const FRunLevel& First, int32 RunSeed);
}
