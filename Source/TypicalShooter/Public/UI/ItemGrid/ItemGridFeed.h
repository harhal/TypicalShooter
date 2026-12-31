// Keeps what the grid shows about items (ItemGridDisplay) up to date with an inventory: after every recount of the builds of its owner, or
// after every change of the layout if the inventory has no builds - a container.

#pragma once

#include "CoreMinimal.h"
#include "UI/ItemGrid/ItemGridDisplay.h"

class UInventoryComponent;

class TYPICALSHOOTER_API FItemGridFeed
{
public:
	explicit FItemGridFeed(TFunction<void()> InOnChanged);
	~FItemGridFeed();
	UE_NONCOPYABLE(FItemGridFeed)

	/** Null = nothing. */
	void Follow(UInventoryComponent* InInventory);
	FItemGridDisplay Get() const;
	/** Null for a container. */
	UItemBuildComponent* GetBuilds() const { return Builds.Get(); }

	/** The builds counted from Inventory; null if its owner has none. */
	static UItemBuildComponent* FindBuilds(const UInventoryComponent& Inventory);

private:
	TFunction<void()> OnChanged;
	TWeakObjectPtr<UInventoryComponent> Inventory;
	TWeakObjectPtr<UItemBuildComponent> Builds;
	FDelegateHandle Handle;
};
