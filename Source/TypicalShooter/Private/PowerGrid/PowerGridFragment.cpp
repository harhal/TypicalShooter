#include "PowerGrid/PowerGridFragment.h"

#include "InventoryItem.h"

const FPowerReceiverParams* FPowerReceiverParams::Find(const UObject* ReceiverItem)
{
	const UInventoryItem* Item = Cast<UInventoryItem>(ReceiverItem);
	const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
	const FPowerGrid_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FPowerGrid_ItemFragment>() : nullptr;
	return Fragment ? &Fragment->Receiver : nullptr;
}
