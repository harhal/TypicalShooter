#include "Items/PowerResourceFragment.h"

#include "Algo/Count.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"

bool PowerResource::IsOfKind(const UInventoryItem* Item, const EPowerResourceKind Kind)
{
	const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
	const FPowerResource_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FPowerResource_ItemFragment>() : nullptr;
	return Fragment && Fragment->Kind == Kind;
}

int32 PowerResource::Count(const UInventoryComponent& Inventory, const EPowerResourceKind Kind)
{
	return static_cast<int32>(Algo::CountIf(Inventory.GetPlacedItems(), [Kind](const TPair<UInventoryItem*, FHhAxialCoord>& Placed)
	{
		return IsOfKind(Placed.Key, Kind);
	}));
}
