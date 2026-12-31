// Items for the presets of the balance lab's tests: the shield of the game's starting set does not lie in the shield slot, closed at
// the start (ItemUpgrades R27).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceItemBuild.h"
#include "BalanceLab/BalancePreset.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Tests/ShieldItemFixture.h"

namespace BalanceLabTest
{
	/** Shield in the shield slot of the game's layout. */
	inline FBalancePresetItem ShieldItem(const ItemBuildFixture::FItem& Shield = ItemBuildFixture::MakeShield())
	{
		FBalancePresetItem Item;
		Item.Manifest = ItemBuildFixture::Manifest(Shield);
		Item.Location = BalanceItemBuild::GetLayout()->Slots.FindByPredicate([](const FInventorySlot& Slot)
		{
			return Slot.Role == ItemBuildTags::Item_Role_Shield;
		})->Location;
		return Item;
	}

	/** What works in the shield slot: stops Limit, cools Cooling per second; 0 = overheated once, it stays so. */
	inline FBalanceItemShield Shield(const float Limit, const float Cooling = 0.f)
	{
		FItemBuildValues Values;
		Values.Properties.Add(ItemBuildTags::Item_Property_MaxHeat, Limit);
		Values.Properties.Add(ItemBuildTags::Item_Property_Cooling, Cooling);
		return FBalanceItemShield(Values);
	}
}

#endif
