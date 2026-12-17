// What a prefab says about its states (TileStates R11, R12), read from its class without spawning it: the generator picks
// tiles by it, the same on every machine.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/States/TileState.h"

struct TYPICALSHOOTER_API FTileStateInfo
{
	/** The prefab has a ULevelStateComponent. */
	bool bHasState = false;
	/** Bits of ETileState (ULevelStateComponent::SupportedStates). */
	int32 SupportedStates = 0;
	/** ULevelStateComponent::Effort. */
	int32 Effort = 0;

	/** A prefab without a state component supports nothing, Ready included. */
	bool Supports(const ETileState State) const { return bHasState && TileStates::Supports(SupportedStates, State); }
};

namespace TileStates
{
	/** Prefab's native or blueprint state component, with the overrides of derived blueprints. */
	TYPICALSHOOTER_API FTileStateInfo Describe(const UClass* Prefab);
}
