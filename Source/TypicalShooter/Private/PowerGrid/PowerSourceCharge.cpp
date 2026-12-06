#include "PowerGrid/PowerSourceCharge.h"

#include "AbilitySystemComponent.h"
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

bool PowerSourceCharge::IsReceiverCharged(const UObject* ReceiverItem)
{
	const UInventoryItem* Receiver = Cast<UInventoryItem>(ReceiverItem);
	return Receiver && Receiver->GetCharge() > 0;
}

void PowerSourceCharge::SpendReceiverCharge(const UObject* ReceiverItem, const int32 Amount)
{
	// Abilities hold their source object as const; the stored charge is server state of the item.
	if (UInventoryItem* Receiver = const_cast<UInventoryItem*>(Cast<UInventoryItem>(ReceiverItem)))
	{
		Receiver->SetCharge(Receiver->GetCharge() - Amount);
	}
}

const UObject* PowerSourceCharge::FindSpecSourceObject(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo)
{
	const UAbilitySystemComponent* Asc = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	const FGameplayAbilitySpec* Spec = Asc ? Asc->FindAbilitySpecFromHandle(Handle) : nullptr;
	return Spec ? Spec->SourceObject.Get() : nullptr;
}

void PowerSourceCharge::SpendForUseOf(const AActor* Avatar, const UObject* ReceiverItem)
{
	const UPowerGridComponent* Grid = Avatar ? Avatar->FindComponentByClass<UPowerGridComponent>() : nullptr;
	if (const UInventoryItem* Receiver = Cast<UInventoryItem>(ReceiverItem); Grid && Receiver && Avatar->HasAuthority())
	{
		SpendForUse(*Grid, *Receiver);
	}
}
