// The builds of an inventory's slots: which item works in each and what its upgrades make of it (ItemUpgrades R2a, R3, R15).
// Counted again on every change of the inventory, on the server and on clients alike, from the replicated layout and the
// replicated built-in items.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ItemBuild/ItemBuildSolver.h"
#include "ItemBuildComponent.generated.h"

class UInventoryComponent;
class UInventoryItem;
class UItemBuildComponent;
struct FInventoryLayoutChange;

DECLARE_MULTICAST_DELEGATE_OneParam(FItemBuildsChangedDelegate, UItemBuildComponent* /*Builds*/);

/** One use of an item in a build; an item upgrading two bases is used twice. */
struct FItemBuildUse
{
	TWeakObjectPtr<UInventoryItem> Item;
	/** Index of the use it upgrades; none for the base. */
	int32 Parent = INDEX_NONE;
	/** Role of the port it lies at; none for the base. */
	FGameplayTag Role;
	FItemBuildValues Values;
};

/** What works in one slot. */
struct TYPICALSHOOTER_API FItemSlotBuild
{
	/** The base first, then its upgrades; empty if nothing works in the slot. */
	TArray<FItemBuildUse> Uses;
	/** The base is the slot's built-in item: it lies in no cell and can't be taken. */
	bool bBuiltIn = false;

	UInventoryItem* GetBase() const { return Uses.IsEmpty() ? nullptr : Uses[0].Item.Get(); }
	/** Final numbers and traits of the base; null if nothing works in the slot. */
	const FItemBuildValues* GetValues() const { return Uses.IsEmpty() ? nullptr : &Uses[0].Values; }
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UItemBuildComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UItemBuildComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void ReadyForReplication() override;

	/** Follows InInventory (null = none). Done automatically for the owner's first inventory. */
	void SetInventory(UInventoryComponent* InInventory);
	UInventoryComponent* GetInventory() const { return Inventory.Get(); }

	/** Parallel to the slots of the inventory's layout; empty for an inventory without slots. */
	TConstArrayView<FItemSlotBuild> GetSlotBuilds() const { return SlotBuilds; }
	/** Null for no such slot. */
	const FItemSlotBuild* GetSlotBuild(int32 Slot) const { return SlotBuilds.IsValidIndex(Slot) ? &SlotBuilds[Slot] : nullptr; }

	/** The builds as they would be with Items lying in the inventory instead of its own ones; parallel to GetSlotBuilds. */
	TArray<FItemSlotBuild> Preview(TConstArrayView<TPair<UInventoryItem*, FHhAxialCoord>> Items) const;

	/** The first slot of Role, INDEX_NONE without one. */
	int32 FindSlot(const FGameplayTag& Role) const;

	/** Upgrades of the slot's supply (R46); 0 from the start. */
	int32 GetSlotLevel(const int32 Slot) const { return SlotLevels.IsValidIndex(Slot) ? SlotLevels[Slot] : 0; }
	/** Server: by slot, a missing one is 0. May come before the inventory gets its slots. */
	void SetSlotLevels(const TArray<int32>& Levels);
	/** Server. False if there is no such slot or its supply is at the last level. */
	bool UpgradeSlot(int32 Slot);

	/** Fires after every recount. */
	FItemBuildsChangedDelegate& GetBuildsChangedDelegate() { return BuildsChangedDelegate; }

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	void Recalculate();
	void HandleLayoutChanged(UInventoryComponent* ChangedInventory, const FInventoryLayoutChange& Change) { Recalculate(); }
	/** The server makes the built-in items of the open slots, one lies ready even while another item works in the slot. */
	void MakeBuiltInItems();
	/** Null if the slot has none or a client has not got it yet. */
	UInventoryItem* GetBuiltInItem(const int32 Slot) const { return BuiltInItems.IsValidIndex(Slot) ? BuiltInItems[Slot] : nullptr; }

	TWeakObjectPtr<UInventoryComponent> Inventory;
	FDelegateHandle LayoutChangedHandle;
	FDelegateHandle CellsChangedHandle;

	/** By slot. They live as long as the component, so that their state outlasts another weapon in the slot. */
	UPROPERTY(Transient, ReplicatedUsing = OnRep_BuiltInItems)
	TArray<TObjectPtr<UInventoryItem>> BuiltInItems;

	UFUNCTION()
	void OnRep_BuiltInItems() { Recalculate(); }

	UPROPERTY(Transient, ReplicatedUsing = OnRep_SlotLevels)
	TArray<int32> SlotLevels;

	UFUNCTION()
	void OnRep_SlotLevels() { Recalculate(); }

	TArray<FItemSlotBuild> SlotBuilds;
	FItemBuildsChangedDelegate BuildsChangedDelegate;
};
