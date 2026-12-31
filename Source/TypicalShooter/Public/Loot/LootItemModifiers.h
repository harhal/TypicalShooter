// Puts the picked rarity modifiers into an item (ItemUpgrades R30).

#pragma once

#include "CoreMinimal.h"

class ULootModifier;
struct FInventoryItemManifest;

namespace LootItemModifiers
{
	/** Adds what every modifier gives to the item's FItemBuild_ItemFragment and its line to the description; an item without the
	 *  fragment stays as it is. */
	TYPICALSHOOTER_API void Apply(FInventoryItemManifest& Manifest, TConstArrayView<const ULootModifier*> Modifiers, FRandomStream& Stream, float LevelMultiplier);
}
