// What an item is (ItemUpgrades R54a): tags of one level, an item may have several - a soul is Junk and Soul. A role says what an item
// works as, a tag what it is: shops ask for them, abilities take items by them.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

class UInventoryItem;
struct FInventoryItemManifest;

namespace ItemTags
{
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Kind);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Kind_Junk);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Kind_Chrome);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Kind_Sulfur);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Kind_Blood);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Kind_Bone);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Kind_Ichor);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Kind_Battery);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Kind_Soul);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Kind_Fuse);

	TYPICALSHOOTER_API bool Has(const FInventoryItemManifest& Manifest, const FGameplayTag& Tag);
	/** False for no item. */
	TYPICALSHOOTER_API bool Has(const UInventoryItem* Item, const FGameplayTag& Tag);
}
