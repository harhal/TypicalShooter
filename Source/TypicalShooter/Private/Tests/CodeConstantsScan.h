// Counts constant numbers and strings in the project's sources (Docs/Conventions.md, "Никаких константных чисел и строк в
// C++"): what the rule allows (neutral values, formula numbers, names and messages the engine needs) is left out.

#pragma once

#include "CoreMinimal.h"
#include "Tests/CodeStructureScan.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace CodeConstants
{
	/** The constants of one source text the rule forbids, as written: numbers and quoted strings. */
	TArray<FString> Find(const FString& Text);

	/** Folder without its Public / Private part ("TypicalShooter/LevelGen/GreyBox") -> constants in its files, tests left out. */
	CodeStructure::FMeasures CountPerFolder(const TArray<CodeStructure::FSourceFile>& Files);
}

#endif
