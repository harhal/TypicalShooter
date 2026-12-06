#include "PowerGrid/PowerSourceCharge.h"

#include "GameFramework/Actor.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/PowerGridFragment.h"

const FPowerSourceParams* PowerSourceCharge::FindChargedSource(const UInventoryItem* Item)
{
	const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
	const FPowerGrid_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FPowerGrid_ItemFragment>() : nullptr;
	return Fragment && Fragment->ItemType == EPowerItemType::Source && Fragment->Source.UsesCharge() ? &Fragment->Source : nullptr;
}

void PowerSourceCharge::SpendForUse(const UPowerGridComponent& Grid, const UInventoryItem& Receiver)
{
	// Collected first: each charge change re-solves the grid (an emptied source switches off).
	for (UInventoryItem* Source : Grid.GetFeedingSources(&Receiver))
	{
		if (FindChargedSource(Source))
		{
			Source->SetCharge(Source->GetCharge() - 1);
		}
	}
}

void PowerSourceCharge::SpendForUseOf(const AActor* Avatar, const UObject* ReceiverItem)
{
	const UPowerGridComponent* Grid = Avatar ? Avatar->FindComponentByClass<UPowerGridComponent>() : nullptr;
	if (const UInventoryItem* Receiver = Cast<UInventoryItem>(ReceiverItem); Grid && Receiver && Avatar->HasAuthority())
	{
		SpendForUse(*Grid, *Receiver);
	}
}
