#include "Shop/JunkItems.h"

#include "InventoryItem.h"
#include "Shop/ShopSettings.h"

FText JunkItems::GetKindName(const EJunkKind Kind)
{
	return GetDefault<UShopSettings>()->KindNames.FindRef(Kind);
}

TOptional<EJunkKind> JunkItems::GetKind(const UInventoryItem* Item)
{
	const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
	const FJunk_ItemFragment* Junk = Manifest ? Manifest->GetFragmentOfType<FJunk_ItemFragment>() : nullptr;
	return Junk ? TOptional<EJunkKind>(Junk->Kind) : TOptional<EJunkKind>();
}
