// Turns a copy of the typical item into one of its varieties (ItemUpgrades R29).

#pragma once

#include "CoreMinimal.h"

struct FInventoryItemManifest;

namespace LootVarietyRoll
{
	/** Rolls the numbers and ports of Manifest by its FLootVariety_ItemFragment and removes the fragment; without one nothing changes. */
	TYPICALSHOOTER_API void Apply(FInventoryItemManifest& Manifest, FRandomStream& Stream, float LevelMultiplier);
}
