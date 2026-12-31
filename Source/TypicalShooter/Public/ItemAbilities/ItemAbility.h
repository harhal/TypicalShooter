// Base of what an item in a slot can do (ItemUpgrades R34-R37): a server ability whose source object is the item. The
// blueprint's graph orders the steps; this class lets it read its item's build and the inventory, and change them.

#pragma once

#include "Abilities/GameplayAbility.h"
#include "ItemAbilities/LinkedAbilities.h"
#include "ItemAbilities/SlotHeatTriggers.h"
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

	/** The slot the item works in, for a linked weapon the one of its host; -1 if in none. */
	UFUNCTION(BlueprintPure, Category = "Item")
	int32 GetItemSlot() const;

	/** Final number of the item with its upgrades, right now; 0 if it has no such property or works in no slot. */
	UFUNCTION(BlueprintPure, Category = "Item", meta = (GameplayTagFilter = "Item.Property"))
	float GetItemProperty(FGameplayTag Property) const;

	UFUNCTION(BlueprintPure, Category = "Item", meta = (GameplayTagFilter = "Damage.Trait,Item.Trait"))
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

	/** Every item of the inventory with this role or trait of its own, or of this kind (Item.Kind). */
	UFUNCTION(BlueprintPure, Category = "Item|Inventory", meta = (GameplayTagFilter = "Item"))
	TArray<UInventoryItem*> FindItems(FGameplayTag Tag) const;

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

	/** The owner is busy cooling some slot, this one or another. */
	UFUNCTION(BlueprintPure, Category = "Item")
	bool IsCoolingSomething() const;

	/** Server. Fires Weapon, linked to the item's weapon port, from Location: a shot in each of Directions that does not touch Ignored.
	 *  Returns the number of projectiles; 0 if it is not linked, lacks power (R48) or the owner has too many in the air (R50).
	 *  It heats nothing: whoever fires decides about the heat (R44). */
	UFUNCTION(BlueprintCallable, Category = "Item|Linked")
	int32 FireLinked(UInventoryItem* Weapon, const FVector& Location, const TArray<FVector>& Directions, AActor* Ignored);

	/** Count directions evenly around Axis, across it. */
	UFUNCTION(BlueprintPure, Category = "Item|Linked")
	static TArray<FVector> GetDirectionsAround(const FVector& Axis, int32 Count);

	/** Server. Destroys an item of the inventory, this one or another. False for a built-in item: it lies in no cell. */
	UFUNCTION(BlueprintCallable, Category = "Item|Inventory")
	bool ConsumeItem(UInventoryItem* Consumed);

	/** What AbsorbItem would take now: the item at the first of the item's own ports for Resource, clockwise from its right face; null if
	 *  there is none. Clients may ask too. */
	UFUNCTION(BlueprintPure, Category = "Item|Inventory", meta = (GameplayTagFilter = "Item.Kind"))
	UInventoryItem* FindResource(FGameplayTag Resource) const;

	/** What the ability can't work without: it absorbs it (R54). Empty = nothing. */
	virtual FGameplayTag GetNeededResource() const { return FGameplayTag(); }

	/** Server. Takes one unit of what FindResource finds and tells OnTrigger. Returns the item it was a unit of, null if nothing was
	 *  taken. When to do it and what it gives is up to the ability (R54). */
	UFUNCTION(BlueprintCallable, Category = "Item|Inventory", meta = (GameplayTagFilter = "Item.Kind"))
	UInventoryItem* AbsorbItem(FGameplayTag Resource);

	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

protected:
	/** Server: the host fires the item from a point, see FireLinked. A weapon that shoots no projectiles says here what it does. */
	UFUNCTION(BlueprintNativeEvent, Category = "Item|Linked")
	int32 FireFrom(const FVector& Location, const TArray<FVector>& Directions, AActor* Ignored);

	/** Final numbers and traits of the item, valid until the inventory changes; null outside a slot. */
	const FItemBuildValues* GetBuildValues() const;

	/** Server: the inventory changed and the item still works in its slot; its numbers may be new. */
	UFUNCTION(BlueprintNativeEvent, Category = "Item")
	void OnBuildChanged();

	/** Server: something happened to a shot of the item or to its slot. It comes only while the item works: a shot that flies on after its weapon
	 *  has left the slot tells nothing (R49). */
	UFUNCTION(BlueprintNativeEvent, Category = "Item")
	void OnTrigger(const FItemTrigger& Trigger);

	/** Of something that happened where the owner is, towards where it aims. */
	FItemTrigger MakeTrigger(const FGameplayTag& Kind, float Amount = 0.f) const;
	/** True: the item is told when its slot jams and when it is cold again (Item.Trigger.Heat). */
	virtual bool TellsJams() const { return false; }
	/** Server: OnTrigger, if the item still works. */
	void Tell(const FItemTrigger& Trigger);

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
	/** Index of the item's use in GetBuild; none if it does not work. */
	int32 GetUseIndex() const;
	/** The ability that gave this one as a linked weapon's. */
	UItemAbility* FindHost(const FGameplayAbilityActorInfo& ActorInfo, const FGameplayAbilitySpecHandle& Handle) const;
	void SyncLinked();
	void HandleHeat(int32 Slot, const FGameplayTag& Kind, float Amount);
	/** Its use at one of the item's own ports. */
	const FItemBuildUse* FindUpgrade(const UInventoryItem* Upgrade) const;
	void HandleBuildsChanged(UItemBuildComponent* ChangedBuilds);
	void HandleItemStateChanged();

	/** What it was given with. A client may get the ability before its item: ask GetItem. */
	TWeakObjectPtr<UInventoryItem> Item;
	TWeakObjectPtr<UItemBuildComponent> Builds;
	/** Server, of a linked weapon's ability; once the host is gone it never works again (R49). */
	TWeakObjectPtr<UItemAbility> Host;
	bool bLinked = false;
	FLinkedAbilities Linked;
	FSlotHeatTriggers HeatTriggers;
	FDelegateHandle BuildsChangedHandle;
	FDelegateHandle StateChangedHandle;
};
