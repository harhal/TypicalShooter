// Turns a copy of the typical item into one of its varieties (ItemUpgrades R29).

#pragma once

#include "CoreMinimal.h"

struct FInventoryItemManifest;
struct FItemBuild_ItemFragment;
struct FLootPropertyVariety;

namespace LootVarietyRoll
{
	/** Rolls the numbers and ports of Manifest by its FLootVariety_ItemFragment and removes the fragment; without one nothing changes. */
	TYPICALSHOOTER_API void Apply(FInventoryItemManifest& Manifest, FRandomStream& Stream, float LevelMultiplier);
	/** Rolls the numbers of Build alone. */
	void ApplyNumbers(FItemBuild_ItemFragment& Build, TConstArrayView<FLootPropertyVariety> Numbers, FRandomStream& Stream, float LevelMultiplier);
}
