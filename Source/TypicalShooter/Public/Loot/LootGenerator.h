// Rolls a concrete item manifest from an item asset (ItemUpgrades R29) or a template of the old power grid (LootGeneration R1, R6, R8).

#pragma once

#include "CoreMinimal.h"
#include "InventoryItemManifest.h"

class UItemDefinition;
class ULootRarity;

struct FLootGenerationParams
{
	int32 Level = 1;
	/** Everything random about the item comes from a stream with this seed. */
	int32 Seed = 0;
	/** Null = no modifiers. Items of an item asset have none yet, only the rarity itself. */
	const ULootRarity* Rarity = nullptr;
};

namespace LootGenerator
{
	TYPICALSHOOTER_API FInventoryItemManifest Generate(const UItemDefinition& Template, const FLootGenerationParams& Params);
}
