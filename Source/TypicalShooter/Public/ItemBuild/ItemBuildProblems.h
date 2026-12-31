// What is wrong with the data of a base or an upgrade (ItemUpgrades R33): told by the asset's validation and the item editor.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

struct FGameplayTagContainer;
struct FItemBuild_ItemFragment;
struct FItemPort;

namespace ItemBuildProblems
{
	/** SlotRoles = roles of the inventory's slots: an item with one of them is a base, with any other an upgrade. */
	TYPICALSHOOTER_API TArray<FString> Find(const FItemBuild_ItemFragment& Build, const FGameplayTagContainer& SlotRoles);
	/** The same for Ports the item may have instead of its own. */
	TYPICALSHOOTER_API TArray<FString> FindInPorts(const FItemBuild_ItemFragment& Build, TConstArrayView<FItemPort> Ports);
}

#endif
