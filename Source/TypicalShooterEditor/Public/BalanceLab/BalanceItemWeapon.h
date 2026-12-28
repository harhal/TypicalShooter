// The weapon a setup has in the weapon slot of its inventory, by the item builds (BalanceLab R2, ItemUpgrades R2a, R17-R19): an
// item of the setup or the slot's built-in one. Its heat is counted as a magazine: the shots before it jams, then the cooling.

#pragma once

#include "BalanceLab/BalanceSetup.h"
#include "CoreMinimal.h"

class UInventorySlotLayout;
class UItemAttackAbility;
struct FItemBuildValues;

namespace BalanceItemWeapon
{
	/** The slots of the project settings. Loads them on the game thread only: call it there before resolving setups on others. */
	const UInventorySlotLayout* GetLayout();

	/** The weapon in the first slot open at the start; unset if nothing there attacks. */
	TOptional<FBalanceWeapon> Find(TConstArrayView<FBalanceSetupItem> Items);

	/** The weapon with the numbers of its build, its trigger kept pressed from the first shot to the jam. */
	TYPICALSHOOTEREDITOR_API FBalanceWeapon Make(const FItemBuildValues& Values, const UItemAttackAbility& Attack);
}
