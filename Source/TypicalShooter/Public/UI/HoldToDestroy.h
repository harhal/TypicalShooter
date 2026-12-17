// Destroying an item takes a held key (InventoryUI R-S11): counts the hold and cancels it when the key is released or
// the item changes. Pure logic; UInventoryUISubsystem owns it, the player controller feeds it.

#pragma once

#include "CoreMinimal.h"

class UInventoryItem;

class TYPICALSHOOTER_API FHoldToDestroy
{
public:
	/** Seconds the key is held. */
	static constexpr float Duration = 0.8f;

	/**
	 * One frame with the key held (or not) over Candidate (nullptr = nothing to destroy). Returns the item once, when
	 * its hold is complete. After that, or after the item changed, the key has to be released first.
	 */
	UInventoryItem* Tick(bool bHeld, UInventoryItem* Candidate, float DeltaTime);

	/** The item being destroyed, nullptr = no hold in progress. */
	UInventoryItem* GetItem() const { return Item.Get(); }
	/** 0..1 of the current hold. */
	float GetProgress() const { return Item.IsValid() ? FMath::Clamp(HeldTime / Duration, 0.f, 1.f) : 0.f; }

private:
	void Stop(bool bInWaitForRelease);

	TWeakObjectPtr<UInventoryItem> Item;
	float HeldTime = 0.f;
	bool bStarted = false;
	bool bWaitForRelease = false;
};
