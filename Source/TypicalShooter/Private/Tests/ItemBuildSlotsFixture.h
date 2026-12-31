// An inventory with slots and its builds in a bare game world, for the tests of what works on top of them.

#pragma once

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "Items/ItemDefinition.h"
#include "Tests/InventoryTestFixture.h"

namespace ItemBuildFixture
{
	inline FInventoryItemManifest Manifest(const FItem& Item)
	{
		FInventoryItemManifest Made;
		Made.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FItemBuild_ItemFragment>(Item.Build));
		return Made;
	}

	/** An inventory with a weapon slot in the centre (Pistol built in) and a shield slot at (3, 0). */
	struct FBuildsFixture : InventoryCoreTest::FFixture
	{
		static constexpr int32 WeaponSlot = 0;
		static constexpr int32 ShieldSlot = 1;
		UItemBuildComponent* Builds = nullptr;

		explicit FBuildsFixture(const FItem& Pistol)
		{
			UItemDefinition* Definition = NewObject<UItemDefinition>();
			Definition->Manifest = Manifest(Pistol);
			UInventorySlotLayout* Layout = NewObject<UInventorySlotLayout>();
			Layout->Radius = 4;
			Layout->Slots = { { FHhAxialCoord(0, 0), Role(TEXT("Weapon")), Definition }, { FHhAxialCoord(3, 0), Role(TEXT("Shield")) } };
			Inventory->SetSlots(Layout, { WeaponSlot, ShieldSlot });
			Builds = NewObject<UItemBuildComponent>(Actor, TEXT("Builds"));
			Builds->RegisterComponent();
		}

		UInventoryItem* Put(const FItem& Item, const int32 Q, const int32 R) const
		{
			return Inventory->AddItem(Manifest(Item), FHhAxialCoord(Q, R));
		}

		UInventoryItem* BaseOf(const int32 Slot) const { return Builds->GetSlotBuild(Slot)->GetBase(); }

		/** -1 if nothing works in the slot. */
		float PowerOf(const int32 Slot) const
		{
			const FItemBuildValues* Values = Builds->GetSlotBuild(Slot)->GetValues();
			return Values ? Values->Get(Property(TEXT("Power"))) : -1.f;
		}
	};
}

#endif
