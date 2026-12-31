// What works in a slot of a setup's inventory, counted by the game's own item builds (BalanceLab R2, ItemUpgrades R2a, R10-R14).

#pragma once

#include "BalanceLab/BalanceSetup.h"
#include "CoreMinimal.h"
#include "ItemBuild/ItemBuildSolver.h"

class UInventorySlotLayout;
struct FInventorySlot;
struct FItemBuild_ItemFragment;

struct FBalanceItemBuild
{
	/** Of the base; belongs to the setup or to the slot's built-in item. */
	const FItemBuild_ItemFragment* Base = nullptr;
	FItemBuildValues Values;
};

namespace BalanceItemBuild
{
	/** The slots of the project settings. Loads them on the game thread only: call it there before resolving setups on others. */
	const UInventorySlotLayout* GetLayout();

	/** What works in Slot: the setup's item of the slot's role or the built-in one; unset if nothing does. */
	TOptional<FBalanceItemBuild> Find(TConstArrayView<FBalanceSetupItem> Items, const FInventorySlot& Slot);
}
