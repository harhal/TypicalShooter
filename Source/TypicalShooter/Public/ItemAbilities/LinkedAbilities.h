// The abilities of the weapons at the weapon ports of an item (ItemUpgrades R41): whoever works with the item gives them to the
// same owner without a button, and takes them away when a weapon is unlinked or its host's ability is gone. Server only.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySpecHandle.h"

class UAbilitySystemComponent;
class UInventoryItem;
class UItemAbility;

class FLinkedAbilities
{
public:
	/** Gives the abilities of the new Weapons, takes the ones of the weapons that are not there any more. */
	void Sync(UAbilitySystemComponent& Asc, TConstArrayView<UInventoryItem*> Weapons);

	bool Contains(const FGameplayAbilitySpecHandle& Handle) const;
	/** Null for a weapon that is not linked or got no ability yet. */
	UItemAbility* Find(UAbilitySystemComponent& Asc, const UInventoryItem* Weapon) const;

private:
	struct FLink
	{
		TWeakObjectPtr<UInventoryItem> Weapon;
		FGameplayAbilitySpecHandle Handle;
	};
	TArray<FLink> Links;
};
