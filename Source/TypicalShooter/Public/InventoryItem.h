// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "InventoryItemManifest.h"
#include "StructUtils/InstancedStruct.h"
#include "UI/InventoryItem/InventoryItem_Model.h"
#include "UObject/Object.h"
#include "InventoryItem.generated.h"

/** A number an item remembers (ItemUpgrades R36). */
USTRUCT()
struct FItemStateValue
{
	GENERATED_BODY()

	UPROPERTY()
	FGameplayTag Key;

	UPROPERTY()
	float Value = 0.f;
};

/**
 * Runtime item instance. Replicated as a subobject of the owning UInventoryComponent.
 */
UCLASS(BlueprintType)
class TYPICALSHOOTER_API UInventoryItem : public UObject, public IInventoryItem_Model
{
	GENERATED_BODY()

public:
	virtual bool IsSupportedForNetworking() const override { return true; }
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	void SetItemManifest(const FInventoryItemManifest& NewItemManifest);
	const FInventoryItemManifest* GetItemManifest() const { return ItemManifest.GetPtr<FInventoryItemManifest>(); }

	virtual FSlateBrush GetItemIcon() const override;
	virtual FText GetItemName() const override;
	virtual FText GetItemDescription() const override;
	/** Units in this stack, at least 1. Server-side state, replicated. */
	virtual int32 GetItemCount() const override { return Count; }
	/** Within 1 and GetMaxItemCount; reports the change through the owning inventory's item state event. */
	void SetItemCount(int32 NewCount);
	int32 GetMaxItemCount() const;
	/** The same item, and nothing either of them remembers would get lost in one stack. */
	bool CanStackWith(const UInventoryItem& Other) const;
	virtual TOptional<FItemRarityDisplay> GetItemRarity() const override;

	/** Clockwise 60-degree steps, 0..5. Server-side state, replicated. */
	int32 GetRotation() const { return Rotation; }
	void SetRotation(int32 NewRotation);

	/** Number the item remembers under Key, 0 if none. Server-side state, replicated; it moves with the item. */
	float GetStateValue(const FGameplayTag& Key) const;
	/** Reports the change like SetItemCount. */
	void SetStateValue(const FGameplayTag& Key, float Value);

	/** The count or a remembered number changed; also for an item outside any inventory (a slot's built-in one). */
	FSimpleMulticastDelegate& GetStateChangedDelegate() { return StateChangedDelegate; }

	/** New item with the same manifest and instance state (rotation, count, remembered numbers), owned by Outer (for moving between
	 *  inventories). */
	UInventoryItem* CloneFor(UObject* Outer) const;

protected:
	UPROPERTY(VisibleAnywhere, meta = (BaseStruct = "/Script/TypicalShooter.InventoryItemManifest"), Replicated)
	FInstancedStruct ItemManifest;

	UPROPERTY(VisibleAnywhere, ReplicatedUsing = OnRep_Rotation)
	int32 Rotation = 0;

	/** Clients: report the rotation through the owning inventory's layout event. */
	UFUNCTION()
	void OnRep_Rotation();

	UPROPERTY(VisibleAnywhere, ReplicatedUsing = OnRep_Count)
	int32 Count = 1;

	UFUNCTION()
	void OnRep_Count() { NotifyStateChanged(); }

	UPROPERTY(ReplicatedUsing = OnRep_StateValues)
	TArray<FItemStateValue> StateValues;

	UFUNCTION()
	void OnRep_StateValues() { NotifyStateChanged(); }

	void NotifyStateChanged();

private:
	const FInfo_ItemFragment* GetInfoFragment() const;

	FSimpleMulticastDelegate StateChangedDelegate;
};
