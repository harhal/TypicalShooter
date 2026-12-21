#include "Shop/JunkItems.h"

#include "InventoryItem.h"

#define LOCTEXT_NAMESPACE "JunkItems"

FText JunkItems::GetKindName(const EJunkKind Kind)
{
	switch (Kind)
	{
	case EJunkKind::Sulfur: return LOCTEXT("Sulfur", "Sulfur");
	case EJunkKind::Gossip: return LOCTEXT("Gossip", "Gossip");
	default: return LOCTEXT("Scrap", "Scrap");
	}
}

TOptional<EJunkKind> JunkItems::GetKind(const UInventoryItem* Item)
{
	const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
	const FJunk_ItemFragment* Junk = Manifest ? Manifest->GetFragmentOfType<FJunk_ItemFragment>() : nullptr;
	return Junk ? TOptional<EJunkKind>(Junk->Kind) : TOptional<EJunkKind>();
}

#undef LOCTEXT_NAMESPACE
