#include "UI/ItemGrid/ItemCarrySubsystem.h"

#include "Engine/LocalPlayer.h"
#include "InventoryItem.h"
#include "UI/InventoryUISubsystem.h"

void UItemCarrySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UInventoryUISubsystem>()->OnSelectionChanged.AddWeakLambda(this, [this]() { OnChanged.Broadcast(); });
}

void UItemCarrySubsystem::SetDragged(UInventoryItem* Item)
{
	if (Dragged.Get() != Item)
	{
		Dragged = Item;
		OnChanged.Broadcast();
	}
}

UInventoryItem* UItemCarrySubsystem::GetItem() const
{
	if (UInventoryItem* Item = Dragged.Get())
	{
		return Item;
	}
	return GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>()->GetSelectedItem();
}
