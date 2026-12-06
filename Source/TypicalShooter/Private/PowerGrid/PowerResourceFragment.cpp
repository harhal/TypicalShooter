#include "PowerGrid/PowerResourceFragment.h"

#include "InventoryItem.h"

bool PowerResource::IsOfKind(const UInventoryItem* Item, const EPowerResourceKind Kind)
{
	const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
	const FPowerResource_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FPowerResource_ItemFragment>() : nullptr;
	return Fragment && Fragment->Kind == Kind;
}

bool PowerResource::IsChargedBattery(const UInventoryItem* Item)
{
	return IsOfKind(Item, EPowerResourceKind::Battery) && Item->GetCharge() > 0;
}
