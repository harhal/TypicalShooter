// Cells that do not work for a while (IchorAndBomb R21-R26): the spot, what it does to the builds, fuses. No status here: IchorOutageTest.cpp.

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HhGridFunctions.h"
#include "ItemAbilities/ItemResources.h"
#include "ItemBuild/CellOutage.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Items/ItemTags.h"
#include "UI/ItemGrid/ItemGridDisplay.h"

namespace ItemBuildOutageTest
{
	using namespace ItemBuildFixture;

	FItem MakeGun(const float Power)
	{
		FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Ammo")) });
		Gun.Own(TEXT("Power"), Power);
		Gun.Own(TEXT("MaxHeat"), 100.f);
		Gun.Own(TEXT("Cooling"), 1.f);
		return Gun;
	}

	FItem MakeAmmo()
	{
		FItem Ammo(TEXT("Ammo"), {});
		Ammo.Give(TEXT("Power"), 5.f);
		return Ammo;
	}

	struct FOutage : FBuildsFixture
	{
		FOutage() : FBuildsFixture(MakeGun(1.f)) {}

		UInventoryItem* PutFuse(const int32 Q, const int32 R, const int32 Radius) const
		{
			FFuse_ItemFragment Fuse;
			Fuse.Radius = Radius;
			FInventoryItemManifest Made;
			Made.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FFuse_ItemFragment>(Fuse));
			return Inventory->AddItem(Made, FHhAxialCoord(Q, R));
		}

		bool IsDisabled(const int32 Q, const int32 R) const { return !CellOutage::IsWorking(*Inventory, FHhAxialCoord(Q, R)); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemOutageSpotTest, "TypicalShooter.ItemBuild.Outage.RandomSpot", ItemBuildFixture::Flags)
bool FItemOutageSpotTest::RunTest(const FString& Parameters)
{
	constexpr int32 GridRadius = 5;
	const FRandomStream Stream(7);
	TSet<FHhAxialCoord> Seen;
	int32 Smallest = MAX_int32;
	int32 Biggest = 0;
	for (int32 Try = 0; Try < 2000; ++Try)
	{
		const TArray<FHhAxialCoord> Spot = CellOutage::PickSpot(GridRadius, 1, Stream);
		Smallest = FMath::Min(Smallest, Spot.Num());
		Biggest = FMath::Max(Biggest, Spot.Num());
		Seen.Append(Spot);
		for (const FHhAxialCoord& Cell : Spot)
		{
			if (UHhGridFunctions::GetHexDistance(Cell, FHhAxialCoord(0, 0)) > GridRadius)
			{
				AddError(TEXT("A cell outside the grid"));
				return false;
			}
		}
	}
	TestEqual(TEXT("Any cell of the full grid can be hit"), Seen.Num(), UHhGridFunctions::GetHexSpiralLength(GridRadius));
	TestEqual(TEXT("A cell and its neighbours"), Biggest, 7);
	TestEqual(TEXT("... fewer in a corner of the grid"), Smallest, 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemOutageUpgradeTest, "TypicalShooter.ItemBuild.Outage.ItemsStayButDoNotWork", ItemBuildFixture::Flags)
bool FItemOutageUpgradeTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildOutageTest;
	const FOutage F;
	const UInventoryItem* Gun = F.Put(MakeGun(10.f), 0, 0);
	const UInventoryItem* Ammo = F.Put(MakeAmmo(), 1, 0);
	TestEqual(TEXT("The upgrade works"), F.PowerOf(F.WeaponSlot), 15.f);

	F.Inventory->SetDisabledCells({ FHhAxialCoord(1, 0) });
	TestEqual(TEXT("Disabled, it gives nothing"), F.PowerOf(F.WeaponSlot), 10.f);
	TestTrue(TEXT("... but lies where it was"), F.Inventory->GetItemAt(FHhAxialCoord(1, 0)) == Ammo);
	TestTrue(TEXT("The cell still takes items"), F.Inventory->IsLocationInBounds(FHhAxialCoord(1, 0)));

	F.Inventory->SetDisabledCells({ FHhAxialCoord(3, 0) });
	TestEqual(TEXT("Works again outside the spot"), F.PowerOf(F.WeaponSlot), 15.f);
	TestTrue(TEXT("The gun can be moved into it"), F.Inventory->MoveItem(Gun, FHhAxialCoord(3, 0)));
	TestTrue(TEXT("... and out of it"), F.Inventory->MoveItem(Gun, FHhAxialCoord(0, 0)));
	TestEqual(TEXT("... and works there"), F.PowerOf(F.WeaponSlot), 15.f);

	F.Inventory->SetDisabledCells({});
	TestTrue(TEXT("Nothing is disabled any more"), !F.IsDisabled(3, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemOutagePistolTest, "TypicalShooter.ItemBuild.Outage.BuiltInItemWorks", ItemBuildFixture::Flags)
bool FItemOutagePistolTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildOutageTest;
	const FOutage F;
	const UInventoryItem* Gun = F.Put(MakeGun(10.f), 0, 0);
	F.Put(FItem(TEXT("Shield"), {}), 3, 0);
	USlotHeatComponent* Heat = NewObject<USlotHeatComponent>(F.Actor, TEXT("Heat"));
	Heat->RegisterComponent();
	Heat->AddHeat(F.WeaponSlot, 100.f);
	TestTrue(TEXT("The gun is jammed"), Heat->IsJammed(F.WeaponSlot));

	F.Inventory->SetDisabledCells({ FHhAxialCoord(0, 0), FHhAxialCoord(3, 0) });
	const FItemSlotBuild* Weapon = F.Builds->GetSlotBuild(F.WeaponSlot);
	TestTrue(TEXT("In the disabled slot its own pistol works"), Weapon->bBuiltIn && Weapon->GetBase() && Weapon->GetBase() != Gun);
	TestTrue(TEXT("... as jammed as the slot was"), Heat->IsJammed(F.WeaponSlot) && Heat->GetHeat(F.WeaponSlot) > 0.f);
	TestNull(TEXT("In a slot without one nothing works"), F.BaseOf(F.ShieldSlot));

	F.Inventory->SetDisabledCells({});
	TestTrue(TEXT("Then the gun again"), F.BaseOf(F.WeaponSlot) == Gun);
	TestTrue(TEXT("... still jammed"), Heat->IsJammed(F.WeaponSlot));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemOutageResourceTest, "TypicalShooter.ItemBuild.Outage.ResourceIsNotTaken", ItemBuildFixture::Flags)
bool FItemOutageResourceTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildOutageTest;
	const FOutage F;
	FItemPort Souls;
	Souls.Face = EHexFace::Right;
	Souls.Resource = ItemTags::Item_Kind_Soul;
	const UInventoryItem* Eater = F.Put(FItem(TEXT("Shield"), { Souls }), 1, 0);
	FTags_ItemFragment Tags;
	Tags.Tags.AddTag(ItemTags::Item_Kind_Soul);
	FInventoryItemManifest Soul;
	Soul.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FTags_ItemFragment>(Tags));
	F.Inventory->AddItem(Soul, FHhAxialCoord(2, 0));

	const auto Find = [&]() { return ItemResources::Find(*F.Inventory, *Eater, FHhAxialCoord(1, 0), ItemTags::Item_Kind_Soul); };
	TestNotNull(TEXT("There is a soul at the port"), Find());
	F.Inventory->SetDisabledCells({ FHhAxialCoord(2, 0) });
	TestNull(TEXT("... out of reach in a disabled cell"), Find());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemOutageFuseTest, "TypicalShooter.ItemBuild.Outage.FuseProtects", ItemBuildFixture::Flags)
bool FItemOutageFuseTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildOutageTest;
	const FOutage F;
	F.Put(MakeGun(10.f), 0, 0);
	F.Put(MakeAmmo(), 1, 0);
	const UInventoryItem* Fuse = F.PutFuse(1, -1, 1);
	F.Inventory->SetDisabledCells({ FHhAxialCoord(0, 0), FHhAxialCoord(1, 0), FHhAxialCoord(0, 1), FHhAxialCoord(1, -1) });
	TestEqual(TEXT("What lies by the fuse works"), F.PowerOf(F.WeaponSlot), 15.f);
	TestFalse(TEXT("The fuse protects itself"), F.IsDisabled(1, -1));
	TestTrue(TEXT("The rest of the spot is disabled"), F.IsDisabled(0, 1));
	TestEqual(TEXT("Its own cell and six around"), CellOutage::GetProtected(*F.Inventory, F.Inventory->GetPlacedItems()).Num(), 7);

	F.Inventory->MoveItem(Fuse, FHhAxialCoord(-3, 0));
	TestTrue(TEXT("Taken away, it protects no more"), F.IsDisabled(0, 0) && F.IsDisabled(1, 0));
	F.Inventory->MoveItem(Fuse, FHhAxialCoord(1, -1));
	TestTrue(TEXT("It is not used up"), F.PowerOf(F.WeaponSlot) == 15.f && F.Inventory->GetItemAt(FHhAxialCoord(1, -1)) == Fuse);

	F.Inventory->SetSlots(F.Inventory->GetSlotLayout(), {});
	TestTrue(TEXT("In a closed cell it does not work"), CellOutage::GetProtected(*F.Inventory, F.Inventory->GetPlacedItems()).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemOutageDisplayTest, "TypicalShooter.Inventory.UI.Cell.DisabledAndProtected", ItemBuildFixture::Flags)
bool FItemOutageDisplayTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildOutageTest;
	const FOutage F;
	F.Put(MakeGun(10.f), 0, 0);
	const FItem Spare = MakeGun(1.f);
	const UInventoryItem* SpareItem = F.Put(Spare, -2, 0);
	const auto Show = [&F]() { return ItemGridDisplay::Build(F.Inventory->GetPlacedItems(), F.Builds); };
	const FHhAxialCoord Slot(0, 0);
	const FHhAxialCoord Place(1, 0);
	TestTrue(TEXT("The slot fits a gun"), ItemGridDisplay::FindFits(Show(), *SpareItem).Contains(Slot));

	F.Inventory->SetDisabledCells({ Slot, Place });
	FItemGridDisplay Display = Show();
	TestTrue(TEXT("The disabled cells are shown"), Display.Disabled.Num() == 2 && Display.Disabled.Contains(Slot) && Display.Disabled.Contains(Place));
	TestTrue(TEXT("The gun in one is idle"), Display.FindCell(Slot) && Display.FindCell(Slot)->bIdle);
	TestFalse(TEXT("... another would not work there"), ItemGridDisplay::FindFits(Display, *SpareItem).Contains(Slot));
	TestFalse(TEXT("... and no upgrade in the other"), Display.Places.ContainsByPredicate([&Place](const FItemPlaceDisplay& Each) { return Each.Location == Place; }));

	F.PutFuse(1, -1, 1);
	Display = Show();
	TestTrue(TEXT("Protected cells are not disabled"), Display.Disabled.IsEmpty() && Display.Protected.Num() == 7 && Display.Protected.Contains(Slot));
	return true;
}

#endif
