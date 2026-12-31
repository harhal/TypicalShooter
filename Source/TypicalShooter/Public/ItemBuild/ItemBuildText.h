// The item's description with the numbers of this very copy (ItemUpgrades R29).

#pragma once

#include "CoreMinimal.h"

struct FItemBuild_ItemFragment;

namespace ItemBuildText
{
	/** Format with {Damage} = the item's number of Item.Property.Damage as the project settings write it. An upgrade means what it
	 *  gives, its own number if it gives none; then what the item gives itself. Shares are written as percent. */
	TYPICALSHOOTER_API FText Describe(const FText& Format, const FItemBuild_ItemFragment& Build);
}
