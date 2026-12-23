// Reads the project's sources as text and measures their structure (Docs/Conventions.md, "Код"): file sizes, classes spread
// over several .cpp files, include cycles, systems that include each other. Pure functions over FSourceFile lists.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace CodeStructure
{
	struct FSourceFile
	{
		/** From the Source folder, with forward slashes: "TypicalShooter/Private/Loot/LootRandom.cpp". */
		FString Path;
		FString Text;
	};

	/** Name of what is measured (a file, a class, a pair of systems) -> its measure. */
	using FMeasures = TMap<FString, int32>;

	/** Every .h / .cpp under the project's Source folder. */
	TArray<FSourceFile> LoadSources();

	bool IsTestFile(const FSourceFile& File);

	FMeasures CountLines(const TArray<FSourceFile>& Files);

	/** Class -> number of .cpp files that define its methods. */
	FMeasures CountCppFilesPerClass(const TArray<FSourceFile>& Files);

	/** Headers of one include cycle, the first repeated at the end; empty if there is none. */
	TArray<FString> FindIncludeCycle(const TArray<FSourceFile>& Files);

	/**
	 * "A <-> B" (alphabetical) for systems (folders right under Public / Private) that include each other -> number of
	 * includes in the rarer direction. Files outside a system folder are left out.
	 */
	FMeasures CountMutualIncludes(const TArray<FSourceFile>& Files);

	/**
	 * Violations of "at most Limit": a measure over it that is not Known or grew past its known value, and Known entries
	 * that are within the limit by now (to be removed from the list).
	 */
	TArray<FString> FindViolations(const FMeasures& Measures, int32 Limit, const FMeasures& Known);
}

#endif
