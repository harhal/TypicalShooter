// Items for the presets of the balance lab's tests: the starting set of the game has no grenade receiver (ItemUpgrades R4), and its
// shield does not lie in the shield slot, closed at the start (R27).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceItemBuild.h"
#include "BalanceLab/BalancePreset.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildTags.h"
#include "PowerGrid/ReceiverSlots.h"
#include "Shooting/ShootingTags.h"
#include "Tests/PowerGridTestFixture.h"
#include "Tests/ReceiverTestParams.h"
#include "Tests/ShieldItemFixture.h"
#include "Tests/TestShooting.h"

namespace BalanceLabTest
{
	/** 40 damage for 1 power, in its slot. */
	inline FBalancePresetItem GrenadeReceiver()
	{
		FBalancePresetItem Item;
		Item.Manifest = PowerGridTest::Manifest(EPowerItemType::Receiver);
		FPowerReceiverParams& Receiver = Item.Manifest.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Receiver;
		Receiver.Type = EReceiverSlot::Grenade;
		Receiver.Ability = UTestGrenadeAbility::StaticClass();
		Receiver.RequiredPower = 1;
		Receiver.Grenade = ReceiverTestParams::Grenade();
		Receiver.Grenade.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 40.f);
		Item.Location = ReceiverSlots::GetLocation(EReceiverSlot::Grenade);
		return Item;
	}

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
}

#endif
