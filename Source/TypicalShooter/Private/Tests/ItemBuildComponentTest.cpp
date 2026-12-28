// The builds of the inventory's slots (ItemUpgrades R2, R2a, R3, R15). Bare game world, server side.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "Items/ItemDefinition.h"
#include "Tests/InventoryTestFixture.h"

namespace ItemBuildComponentTest
{
	using namespace ItemBuildFixture;

	FInventoryItemManifest Manifest(const FItem& Item)
	{
		FInventoryItemManifest Made;
		Made.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FItemBuild_ItemFragment>(Item.Build));
		return Made;
	}

	FItem MakeGun(const float Power)
	{
		FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Power")) });
		Gun.Own(TEXT("Power"), Power);
		return Gun;
	}

	FItem MakeBattery()
	{
		FItem Battery(TEXT("Power"), {});
		Battery.Give(TEXT("Power"), 100.f);
		return Battery;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildComponentSlotTest, "TypicalShooter.ItemBuild.Component.WorksInItsSlotOnly", ItemBuildFixture::Flags)
bool FItemBuildComponentSlotTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildComponentTest;
	FBuildsFixture F(MakeGun(10.f));
	FItem Shield(TEXT("Shield"), {});
	Shield.Own(TEXT("Power"), 5.f);

	TestNull(TEXT("Nothing works in an empty slot"), F.BaseOf(F.ShieldSlot));
	UInventoryItem* Placed = F.Put(Shield, 2, 0);
	TestNull(TEXT("A base beside its slot does nothing"), F.BaseOf(F.ShieldSlot));
	F.Inventory->MoveItem(Placed, FHhAxialCoord(3, 0));
	TestTrue(TEXT("In the slot it works"), F.BaseOf(F.ShieldSlot) == Placed);
	TestEqual(TEXT("... with its numbers"), F.PowerOf(F.ShieldSlot), 5.f);
	F.Inventory->RemoveItem(Placed);

	TestNotNull(TEXT("Any item can be put into a slot"), F.Put(MakeGun(1.f), 3, 0));
	TestNull(TEXT("... but one of another role does nothing there"), F.BaseOf(F.ShieldSlot));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildComponentChangesTest, "TypicalShooter.ItemBuild.Component.FollowsInventory", ItemBuildFixture::Flags)
bool FItemBuildComponentChangesTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildComponentTest;
	FBuildsFixture F(MakeGun(10.f));
	UInventoryItem* Gun = F.Put(MakeGun(100.f), 0, 0);
	int32 NumChanges = 0;
	F.Builds->GetBuildsChangedDelegate().AddLambda([&NumChanges](UItemBuildComponent*) { ++NumChanges; });

	UInventoryItem* Battery = F.Put(MakeBattery(), 1, 0);
	TestEqual(TEXT("An upgrade at the port counts at once"), F.PowerOf(F.WeaponSlot), 200.f);
	TestEqual(TEXT("... and is told once"), NumChanges, 1);
	const TArray<FItemBuildUse>& Uses = F.Builds->GetSlotBuild(F.WeaponSlot)->Uses;
	TestTrue(TEXT("The build names the upgrade and its base"), Uses.Num() == 2 && Uses[1].Item == Battery && Uses[1].Parent == 0);

	F.Inventory->RotateItem(Gun);
	TestEqual(TEXT("The port turned away"), F.PowerOf(F.WeaponSlot), 100.f);
	F.Inventory->MoveItem(Battery, FHhAxialCoord(0, 1));
	TestEqual(TEXT("The battery followed it"), F.PowerOf(F.WeaponSlot), 200.f);
	F.Inventory->DestroyItem(Battery);
	TestEqual(TEXT("The battery is gone"), F.PowerOf(F.WeaponSlot), 100.f);

	F.Inventory->SetSlots(nullptr, {});
	TestEqual(TEXT("Without slots there are no builds"), F.Builds->GetSlotBuilds().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildComponentBuiltInTest, "TypicalShooter.ItemBuild.Component.BuiltInItem", ItemBuildFixture::Flags)
bool FItemBuildComponentBuiltInTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildComponentTest;
	FBuildsFixture F(MakeGun(10.f));
	const FItemSlotBuild& Slot = *F.Builds->GetSlotBuild(F.WeaponSlot);
	UInventoryItem* Pistol = Slot.GetBase();
	if (!TestNotNull(TEXT("The empty slot has its built-in item"), Pistol))
	{
		return false;
	}
	TestTrue(TEXT("... known as such"), Slot.bBuiltIn);
	TestEqual(TEXT("It takes no cell"), F.Inventory->GetNumItems(), 0);
	TestFalse(TEXT("... and can't be destroyed"), F.Inventory->DestroyItem(Pistol));

	F.Put(MakeBattery(), 1, 0);
	TestEqual(TEXT("It takes upgrades"), F.PowerOf(F.WeaponSlot), 110.f);
	UInventoryItem* Other = F.Put(MakeBattery(), 0, 0);
	TestTrue(TEXT("An item of another role in the cell leaves it at work"), F.BaseOf(F.WeaponSlot) == Pistol);
	F.Inventory->RemoveItem(Other);

	UInventoryItem* Gun = F.Put(MakeGun(100.f), 0, 0);
	TestTrue(TEXT("A weapon replaces it"), F.BaseOf(F.WeaponSlot) == Gun && !F.Builds->GetSlotBuild(F.WeaponSlot)->bBuiltIn);
	F.Inventory->RemoveItem(Gun);
	TestTrue(TEXT("The same item comes back after the weapon"), F.BaseOf(F.WeaponSlot) == Pistol);

	F.Inventory->SetSlots(F.Inventory->GetSlotLayout(), { F.ShieldSlot });
	TestNull(TEXT("In a closed area it does not work"), F.BaseOf(F.WeaponSlot));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildComponentUnderBuiltInTest, "TypicalShooter.ItemBuild.Component.ItemUnderBuiltInUpgrades", ItemBuildFixture::Flags)
bool FItemBuildComponentUnderBuiltInTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildComponentTest;
	// The pistol takes a cell-mate's neighbour, which in turn is fed from the pistol's own cell.
	FBuildsFixture F(MakeGun(10.f));
	FItem Amplifier(TEXT("Power"), { Port(EHexFace::Left, TEXT("Power")) });
	Amplifier.Own(TEXT("Power"), 0.f);
	Amplifier.Give(TEXT("Power"), 1000.f).Conditions.Add(AtLeast(TEXT("Power"), 100.f));
	F.Put(Amplifier, 1, 0);
	TestEqual(TEXT("The amplifier has no power"), F.PowerOf(F.WeaponSlot), 10.f);
	F.Put(MakeBattery(), 0, 0);
	TestEqual(TEXT("The battery in the pistol's cell feeds it"), F.PowerOf(F.WeaponSlot), 1010.f);
	return true;
}

#endif
