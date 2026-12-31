// The weapon a setup has in the weapon slot of its inventory, by the item builds (BalanceLab R2, ItemUpgrades R2a, R17-R19): an
// item of the setup or the slot's built-in one. Its heat is counted as the shots before it jams, then the time it is cooled down in.

#pragma once

#include "BalanceLab/BalanceSetup.h"
#include "CoreMinimal.h"

class UItemAttackAbility;
struct FItemBuildValues;

namespace BalanceItemWeapon
{
	/** The weapon in the first slot open at the start; unset if nothing there attacks. */
	TOptional<FBalanceWeapon> Find(TConstArrayView<FBalanceSetupItem> Items);

	/** The weapon with the numbers of its build, its trigger kept pressed from the first shot to the jam. Jammed, it is cooled
	 *  with the button held: ActiveCooling per second on top of its own (ItemUpgrades R20). */
	TYPICALSHOOTEREDITOR_API FBalanceWeapon Make(const FItemBuildValues& Values, const UItemAttackAbility& Attack, float ActiveCooling);
}
