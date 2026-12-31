// Words about an item's numbers: its description with the numbers of this very copy (ItemUpgrades R29), the parts of a number (R39).

#pragma once

#include "CoreMinimal.h"
#include "ItemBuild/ItemBuildSolver.h"

struct FItemPropertyInfo;

namespace ItemBuildText
{
	/** Format with {Damage} = the item's number of Item.Property.Damage as the project settings write it. An upgrade means what it
	 *  gives, its own number if it gives none; then what the item gives itself. Shares are written as percent. */
	TYPICALSHOOTER_API FText Describe(const FText& Format, const FItemBuild_ItemFragment& Build);

	/** "+5", "+25%": with the sign. */
	TYPICALSHOOTER_API FText WriteChange(const FItemPropertyInfo& Info, EItemContributionKind Kind, float Value);
	/** "own +10, Rockets +5"; empty for a number made of nothing but the item's own. GetName = of the item of a node. */
	TYPICALSHOOTER_API FText JoinParts(const FItemPropertyInfo& Info, TConstArrayView<FItemValuePart> Parts, TFunctionRef<FText(int32 Node)> GetName);
}
