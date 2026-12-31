#include "ItemBuild/ItemBuildComponent.h"

#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemBuild/CellOutage.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "Items/ItemDefinition.h"
#include "Net/UnrealNetwork.h"

namespace ItemBuildComponentLocal
{
	const FItemBuild_ItemFragment* GetBuildFragment(const UInventoryItem* Item)
	{
		const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
		return Manifest ? Manifest->GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	}

	/** Items and what the solver needs of them, by the same index. */
	struct FPlacedItems
	{
		TArray<UInventoryItem*> Items;
		TArray<FItemBuildPlacement> Placements;

		int32 Add(UInventoryItem* Item, const FHhAxialCoord& Location)
		{
			Placements.Add({ Location, Item->GetRotation(), GetBuildFragment(Item) });
			return Items.Add(Item);
		}

		/** The item lying in the slot, if it works there. */
		int32 FindBase(const FInventorySlot& Slot) const
		{
			return Placements.IndexOfByPredicate([&Slot](const FItemBuildPlacement& Placed)
			{
				return Placed.Location == Slot.Location && Placed.Build && Placed.Build->HasRole(Slot.Role);
			});
		}
	};

	TArray<FItemBuildUse> Solve(const FPlacedItems& Placed, const int32 Base, const FItemSupply& Supply)
	{
		const UItemBuildSettings& Settings = *GetDefault<UItemBuildSettings>();
		const TArray<FItemUpgradeNode> Nodes = ItemUpgradeTree::Build(Placed.Placements, Base, Settings.MaxUpgradeDepth);
		TArray<FItemBuildValues> Values = ItemBuildSolver::Solve(Placed.Placements, Nodes, Settings, Supply);
		TArray<FItemBuildUse> Uses;
		for (int32 Node = 0; Node < Nodes.Num(); ++Node)
		{
			const FItemPort* Port = Nodes[Node].Port;
			Uses.Add({ Placed.Items[Nodes[Node].Item], Nodes[Node].Parent, Port ? Port->Role : FGameplayTag(), MoveTemp(Values[Node]) });
		}
		return Uses;
	}
}

UItemBuildComponent::UItemBuildComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	bReplicateUsingRegisteredSubObjectList = true;
}

void UItemBuildComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, BuiltInItems);
	DOREPLIFETIME(ThisClass, SlotLevels);
}

void UItemBuildComponent::ReadyForReplication()
{
	Super::ReadyForReplication();
	for (UInventoryItem* Item : BuiltInItems)
	{
		if (Item)
		{
			AddReplicatedSubObject(Item);
		}
	}
}

void UItemBuildComponent::OnRegister()
{
	Super::OnRegister();
	if (!Inventory.IsValid())
	{
		SetInventory(UInventoryComponent::FindInventory(GetOwner()));
	}
}

void UItemBuildComponent::OnUnregister()
{
	SetInventory(nullptr);
	Super::OnUnregister();
}

void UItemBuildComponent::SetInventory(UInventoryComponent* InInventory)
{
	if (UInventoryComponent* Old = Inventory.Get())
	{
		Old->GetLayoutChangedDelegate().Remove(LayoutChangedHandle);
		Old->GetGridRadiusChangedDelegate()->Remove(CellsChangedHandle);
	}
	LayoutChangedHandle.Reset();
	CellsChangedHandle.Reset();
	Inventory = InInventory;
	if (InInventory)
	{
		LayoutChangedHandle = InInventory->GetLayoutChangedDelegate().AddUObject(this, &ThisClass::HandleLayoutChanged);
		CellsChangedHandle = InInventory->GetGridRadiusChangedDelegate()->AddUObject(this, &ThisClass::Recalculate);
	}
	Recalculate();
}

void UItemBuildComponent::MakeBuiltInItems()
{
	const UInventorySlotLayout* Layout = Inventory.IsValid() ? Inventory->GetSlotLayout() : nullptr;
	if (!Layout || !GetOwner()->HasAuthority())
	{
		return;
	}
	BuiltInItems.SetNum(FMath::Max(BuiltInItems.Num(), Layout->Slots.Num()));
	for (int32 Slot = 0; Slot < Layout->Slots.Num(); ++Slot)
	{
		const UItemDefinition* Definition = Layout->Slots[Slot].BuiltInItem;
		if (Definition && !BuiltInItems[Slot] && Inventory->IsAreaOpen(Slot))
		{
			BuiltInItems[Slot] = Definition->Manifest.ManifestItem(this);
			if (IsReadyForReplication())
			{
				AddReplicatedSubObject(BuiltInItems[Slot]);
			}
		}
	}
}

int32 UItemBuildComponent::FindSlot(const FGameplayTag& Role) const
{
	const UInventorySlotLayout* Layout = Inventory.IsValid() ? Inventory->GetSlotLayout() : nullptr;
	return Layout ? Layout->Slots.IndexOfByPredicate([&Role](const FInventorySlot& Slot) { return Slot.Role == Role; }) : INDEX_NONE;
}

void UItemBuildComponent::SetSlotLevels(const TArray<int32>& Levels)
{
	SlotLevels = Levels;
	Recalculate();
}

bool UItemBuildComponent::UpgradeSlot(const int32 Slot)
{
	const UInventorySlotLayout* Layout = Inventory.IsValid() ? Inventory->GetSlotLayout() : nullptr;
	if (!Layout || !Layout->Slots.IsValidIndex(Slot) || GetSlotLevel(Slot) >= Layout->Slots[Slot].Supply.GetMaxLevel())
	{
		return false;
	}
	SlotLevels.SetNumZeroed(FMath::Max(SlotLevels.Num(), Slot + 1));
	++SlotLevels[Slot];
	Recalculate();
	return true;
}

void UItemBuildComponent::Recalculate()
{
	MakeBuiltInItems();
	SlotBuilds = Inventory.IsValid() ? Preview(Inventory->GetPlacedItems()) : TArray<FItemSlotBuild>();
	BuildsChangedDelegate.Broadcast(this);
}

TArray<FItemSlotBuild> UItemBuildComponent::Preview(const TConstArrayView<TPair<UInventoryItem*, FHhAxialCoord>> Items) const
{
	using namespace ItemBuildComponentLocal;
	TArray<FItemSlotBuild> Builds;
	const UInventoryComponent* InventoryPtr = Inventory.Get();
	const UInventorySlotLayout* Layout = InventoryPtr ? InventoryPtr->GetSlotLayout() : nullptr;
	if (!Layout)
	{
		return Builds;
	}
	const TArray<FHhAxialCoord> Disabled = CellOutage::GetDisabled(*InventoryPtr, Items);
	FPlacedItems Placed;
	for (const TPair<UInventoryItem*, FHhAxialCoord>& Item : Items)
	{
		if (InventoryPtr->IsLocationInBounds(Item.Value) && !Disabled.Contains(Item.Value)) // an area may have closed over its items
		{
			Placed.Add(Item.Key, Item.Value);
		}
	}
	Builds.SetNum(Layout->Slots.Num());
	for (int32 Slot = 0; Slot < Builds.Num(); ++Slot)
	{
		FItemSlotBuild& Build = Builds[Slot];
		const FItemSupply Supply = Layout->Slots[Slot].Supply.Get(GetSlotLevel(Slot));
		const int32 Base = Placed.FindBase(Layout->Slots[Slot]);
		if (Base != INDEX_NONE)
		{
			Build.Uses = Solve(Placed, Base, Supply);
		}
		else if (UInventoryItem* BuiltIn = InventoryPtr->IsAreaOpen(Slot) ? GetBuiltInItem(Slot) : nullptr)
		{
			// Only its own build knows it, and there an item lying in the cell comes first.
			FPlacedItems WithBuiltIn = Placed;
			const int32 BuiltInBase = WithBuiltIn.Add(BuiltIn, Layout->Slots[Slot].Location);
			Build.Uses = Solve(WithBuiltIn, BuiltInBase, Supply);
			Build.bBuiltIn = true;
		}
	}
	return Builds;
}
