#include "UI/ItemGrid/ItemCarrySubsystem.h"

#include "Engine/LocalPlayer.h"
#include "InventoryComponent.h"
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

void UItemCarrySubsystem::SetPointedCell(const UInventoryComponent* Inventory, const TOptional<FHhAxialCoord>& Cell)
{
	if (Cell)
	{
		PointedInventory = Inventory;
		PointedCell = *Cell;
	}
	else if (PointedInventory.Get() == Inventory) // another grid may already have the mouse
	{
		PointedInventory.Reset();
	}
	if (GetItem())
	{
		OnChanged.Broadcast();
	}
}

TOptional<FInventoryMove> UItemCarrySubsystem::GetMove() const
{
	const UInventoryUISubsystem* UISubsystem = GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>();
	const bool bCursor = !Dragged.IsValid() && UISubsystem->IsCursorActive();
	UInventoryItem* Item = GetItem();
	const UInventoryComponent* Source = Item ? Item->GetTypedOuter<UInventoryComponent>() : nullptr;
	const UInventoryComponent* Target = bCursor ? UInventoryComponent::FindInventory(UISubsystem->GetCursorContainer()) : PointedInventory.Get();
	return Source && Target ? FInventoryMove{ Item, Source, Target, bCursor ? UISubsystem->GetCursorLocation() : PointedCell } : TOptional<FInventoryMove>();
}

UInventoryItem* UItemCarrySubsystem::GetItem() const
{
	if (UInventoryItem* Item = Dragged.Get())
	{
		return Item;
	}
	return GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>()->GetSelectedItem();
}
