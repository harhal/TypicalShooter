// Which slots the players cannot use yet: loot leaves their items out (LootGeneration R15).

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class UInventoryComponent;

namespace LootAreas
{
	/** Slot roles closed for every one of Inventories. */
	TYPICALSHOOTER_API FGameplayTagContainer GetClosedRoles(TConstArrayView<const UInventoryComponent*> Inventories);

	/** Server: closed for every player in the world; before the first pawn, whatever is not open at the start of a run. */
	TYPICALSHOOTER_API FGameplayTagContainer GetClosedRoles(const UWorld& World);
}
