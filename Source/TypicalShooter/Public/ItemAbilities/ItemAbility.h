// Base of what an item in a slot can do (ItemUpgrades R34-R37): a server ability whose source object is the item. The
// blueprint's graph orders the steps; this class lets it read its item's build and the inventory, and change them.

#pragma once

#include "Abilities/GameplayAbility.h"
#include "ItemAbility.generated.h"

class UInventoryComponent;
class UInventoryItem;
class UItemBuildComponent;
struct FItemTrigger;
struct FItemBuildUse;
struct FItemBuildValues;
struct FItemSlotBuild;

UCLASS(Abstract, Blueprintable)
class TYPICALSHOOTER_API UItemAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UItemAbility();

	/** The item that gives the ability. */
	UFUNCTION(BlueprintPure, Category = "Item")
	UInventoryItem* GetItem() const;

	/** The slot the item works in; -1 if in none. */
	UFUNCTION(BlueprintPure, Category = "Item")
	int32 GetItemSlot() const;

	/** Final number of the item with its upgrades, right now; 0 if it has no such property or works in no slot. */
	UFUNCTION(BlueprintPure, Category = "Item", meta = (GameplayTagFilter = "Item.Property"))
	float GetItemProperty(FGameplayTag Property) const;

	UFUNCTION(BlueprintPure, Category = "Item", meta = (GameplayTagFilter = "Damage.Trait"))
	bool HasItemTrait(FGameplayTag Trait) const;

	/** Upgrades at the item's own ports of Role, clockwise from its right face. */
	UFUNCTION(BlueprintPure, Category = "Item", meta = (GameplayTagFilter = "Item.Role"))
	TArray<UInventoryItem*> GetUpgrades(FGameplayTag Role) const;

	/** Final number of an upgrade at one of the item's own ports; 0 for any other item. */
	UFUNCTION(BlueprintPure, Category = "Item", meta = (GameplayTagFilter = "Item.Property"))
	float GetUpgradeProperty(const UInventoryItem* Upgrade, FGameplayTag Property) const;

	/** What works in Slot, the built-in item included; null if nothing does. */
	UFUNCTION(BlueprintPure, Category = "Item|Inventory")
	UInventoryItem* GetItemInSlot(int32 Slot) const;

	/** Items in the cells around the item's slot. */
	UFUNCTION(BlueprintPure, Category = "Item|Inventory")
	TArray<UInventoryItem*> GetNeighbors() const;

	/** Every item of the inventory with this role or trait of its own. */
	UFUNCTION(BlueprintPure, Category = "Item|Inventory", meta = (GameplayTagFilter = "Item"))
	TArray<UInventoryItem*> FindItems(FGameplayTag RoleOrTrait) const;

	/** Number the item remembers under Key; 0 if none. */
	UFUNCTION(BlueprintPure, Category = "Item|State", meta = (GameplayTagFilter = "Item.State"))
	float GetItemState(FGameplayTag Key) const;

	/** Server. The number moves with the item. False without a key or an item. */
	UFUNCTION(BlueprintCallable, Category = "Item|State", meta = (GameplayTagFilter = "Item.State"))
	bool SetItemState(FGameplayTag Key, float Value);

	/** Server. Heats the item's slot. False if the item does not heat or is jammed. */
	UFUNCTION(BlueprintCallable, Category = "Item")
	bool AddHeat(float Amount);

	/** The item's slot reached its heat limit and is not cold yet. */
	UFUNCTION(BlueprintPure, Category = "Item")
	bool IsJammed() const;

	/** The character cools the item's slot actively now (R20): its weapon does not fire. */
	UFUNCTION(BlueprintPure, Category = "Item")
	bool IsActivelyCooled() const;

	/** Server. Destroys an item of the inventory, this one or another. False for a built-in item: it lies in no cell. */
	UFUNCTION(BlueprintCallable, Category = "Item|Inventory")
	bool ConsumeItem(UInventoryItem* Consumed);

	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

protected:
	/** Final numbers and traits of the item, valid until the inventory changes; null outside a slot. */
	const FItemBuildValues* GetBuildValues() const;

	/** Server: the inventory changed and the item still works in its slot; its numbers may be new. */
	UFUNCTION(BlueprintNativeEvent, Category = "Item")
	void OnBuildChanged();

	/** Server: something happened to a shot of the item. It comes only while the item works: a shot that flies on after its weapon
	 *  has left the slot tells nothing (R49). */
	UFUNCTION(BlueprintNativeEvent, Category = "Item")
	void OnTrigger(const FItemTrigger& Trigger);

	/** Server: a number the item remembers changed. */
	UFUNCTION(BlueprintNativeEvent, Category = "Item")
	void OnItemStateChanged();

	/** Server: the item no longer works in its slot, the ability is being taken away. */
	UFUNCTION(BlueprintNativeEvent, Category = "Item")
	void OnRemovedFromSlot();

private:
	bool IsOnServer() const;
	UInventoryComponent* GetInventory() const;
	const FItemSlotBuild* GetBuild() const;
	/** Its use at one of the item's own ports. */
	const FItemBuildUse* FindUpgrade(const UInventoryItem* Upgrade) const;
	void HandleBuildsChanged(UItemBuildComponent* ChangedBuilds);
	void HandleItemStateChanged();

	/** What it was given with. A client may get the ability before its item: ask GetItem. */
	TWeakObjectPtr<UInventoryItem> Item;
	TWeakObjectPtr<UItemBuildComponent> Builds;
	FDelegateHandle BuildsChangedHandle;
	FDelegateHandle StateChangedHandle;
};
