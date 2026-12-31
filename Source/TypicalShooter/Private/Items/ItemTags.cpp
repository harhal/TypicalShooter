#include "Items/ItemTags.h"

#include "InventoryItem.h"
#include "ItemFragment.h"

namespace ItemTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Kind, "Item.Kind", "What an item is; an item may have several (ItemUpgrades R54a)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Kind_Junk, "Item.Kind.Junk", "Shops take it for their goods");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Kind_Chrome, "Item.Kind.Chrome", "Chrome plates");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Kind_Sulfur, "Item.Kind.Sulfur", "Sulfur");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Kind_Blood, "Item.Kind.Blood", "A bottle of blood");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Kind_Bone, "Item.Kind.Bone", "A bone");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Kind_Ichor, "Item.Kind.Ichor", "A bottle of ichor");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Kind_Battery, "Item.Kind.Battery", "A battery: powers mechanisms and items too");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Kind_Soul, "Item.Kind.Soul", "A soul: powers mechanisms too");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Kind_Fuse, "Item.Kind.Fuse", "A fuse: protects the cells around it");
}

bool ItemTags::Has(const FInventoryItemManifest& Manifest, const FGameplayTag& Tag)
{
	const FTags_ItemFragment* Fragment = Manifest.GetFragmentOfType<FTags_ItemFragment>();
	return Fragment && Fragment->Tags.HasTag(Tag);
}

bool ItemTags::Has(const UInventoryItem* Item, const FGameplayTag& Tag)
{
	const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
	return Manifest && Has(*Manifest, Tag);
}
