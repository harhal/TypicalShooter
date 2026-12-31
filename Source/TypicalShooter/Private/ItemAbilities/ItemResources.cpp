#include "ItemAbilities/ItemResources.h"

#include "Hex/HexFaces.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemBuild/CellOutage.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "Items/ItemTags.h"

UInventoryItem* ItemResources::Find(const UInventoryComponent& Inventory, const UInventoryItem& Base, const FHhAxialCoord& Location, const FGameplayTag& Resource)
{
	const FInventoryItemManifest* Manifest = Base.GetItemManifest();
	const FItemBuild_ItemFragment* Build = Manifest ? Manifest->GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	if (!Build || !Resource.IsValid())
	{
		return nullptr;
	}
	for (int32 FaceIndex = 0; FaceIndex < HexFaces::Num; ++FaceIndex)
	{
		const EHexFace Face = HexFaces::FromIndex(FaceIndex);
		const FItemPort* Port = Build->FindPort(Face, Base.GetRotation());
		if (!Port || Port->Resource != Resource)
		{
			continue;
		}
		const FHhAxialCoord Cell = HexFaces::GetNeighbor(Location, Face);
		UInventoryItem* Item = CellOutage::IsWorking(Inventory, Cell) ? Inventory.GetItemAt(Cell) : nullptr; // an area may have closed over it
		if (ItemTags::Has(Item, Resource))
		{
			return Item;
		}
	}
	return nullptr;
}
