// Checks that a set of tile templates can build any level (LevelGeneration R9).

#pragma once

#include "CoreMinimal.h"

class ULevelTileTemplate;

namespace LevelTemplateSetValidator
{
	/** Some template with an allowed rotation can have passages on all faces of Mask (bit per EHexFace). */
	TYPICALSHOOTER_API bool CoversPassageMask(const TArray<const ULevelTileTemplate*>& Templates, int32 Mask);

	/** A flat template open on every face in some rotation: with it template matching never gets stuck. */
	TYPICALSHOOTER_API bool HasUniversalTemplate(const TArray<const ULevelTileTemplate*>& Templates);

	/** Human-readable problems of the set; empty = the set can build any level. */
	TYPICALSHOOTER_API TArray<FString> Validate(const TArray<const ULevelTileTemplate*>& Templates);
}
