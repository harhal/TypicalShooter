// What the inventory grid shows about builds (ItemUpgrades R38, R38a-R38c): ports, connections, free places, slots. No widgets.

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/ItemTags.h"
#include "UI/ItemGrid/ItemGridDisplay.h"

namespace ItemGridDisplayTest
{
	using namespace ItemBuildFixture;

	FItem MakePistol()
	{
		FItem Pistol(TEXT("Weapon"), { Port(EHexFace::Left, TEXT("Power")) });
		Pistol.Own(TEXT("Power"), 1.f);
		return Pistol;
	}

	struct FGrid : FBuildsFixture
	{
		FGrid() : FBuildsFixture(MakePistol()) {}

		FItemGridDisplay Show() const { return ItemGridDisplay::Build(Inventory->GetPlacedItems(), Builds); }
	};

	const FItemPlaceDisplay* FindPlace(const FItemGridDisplay& Display, const int32 Q, const int32 R)
	{
		return Display.Places.FindByPredicate([Q, R](const FItemPlaceDisplay& Place) { return Place.Location == FHhAxialCoord(Q, R); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemGridPortsTest, "TypicalShooter.Inventory.UI.Cell.PortsAndConnections", ItemBuildFixture::Flags)
bool FItemGridPortsTest::RunTest(const FString& Parameters)
{
	using namespace ItemGridDisplayTest;
	const FGrid Grid;
	const FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Ammo")), Port(EHexFace::Left, TEXT("Power")) });
	const FItem Shells(TEXT("Ammo"), {});
	UInventoryItem* GunItem = Grid.Put(Gun, 0, 0);
	Grid.Put(Shells, 1, 0);
	Grid.Put(Shells, -1, 0);

	const FItemGridDisplay Display = Grid.Show();
	const FItemCellDisplay* Cell = Display.FindCell(FHhAxialCoord(0, 0));
	if (!TestNotNull(TEXT("The gun has a cell"), Cell) || !TestEqual(TEXT("... with two ports"), Cell->Ports.Num(), 2))
	{
		return false;
	}
	TestTrue(TEXT("The item of the cell"), Cell->Item == GunItem && !Cell->bBuiltIn && !Cell->bIdle);
	TestTrue(TEXT("The shells work at the port for ammo"), Cell->Ports[0] == FItemPortDisplay{ EHexFace::Right, Role(TEXT("Ammo")), true });
	TestTrue(TEXT("... but not at the one for power"), Cell->Ports[1] == FItemPortDisplay{ EHexFace::Left, Role(TEXT("Power")), false });
	TestTrue(TEXT("Working shells"), Display.FindCell(FHhAxialCoord(1, 0)) && !Display.FindCell(FHhAxialCoord(1, 0))->bIdle);
	TestTrue(TEXT("Idle shells"), Display.FindCell(FHhAxialCoord(-1, 0)) && Display.FindCell(FHhAxialCoord(-1, 0))->bIdle);

	Grid.Inventory->RotateItem(GunItem);
	const FItemGridDisplay Turned = Grid.Show();
	Cell = Turned.FindCell(FHhAxialCoord(0, 0));
	TestTrue(TEXT("The ports turn with the item"), Cell && Cell->Ports.Num() == 2 && Cell->Ports[0].Face == EHexFace::BottomRight && !Cell->Ports[0].bConnected);

	const FItemGridDisplay Box = ItemGridDisplay::Build(Grid.Inventory->GetPlacedItems(), nullptr);
	TestTrue(TEXT("In a container nothing is idle"), Box.Cells.Num() == 3 && !Box.Cells.ContainsByPredicate([](const FItemCellDisplay& Each) { return Each.bIdle; }));
	TestTrue(TEXT("... and there are no places"), Box.Places.IsEmpty() && Box.Slots.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemGridPlacesTest, "TypicalShooter.Inventory.UI.Cell.PlacesForUpgrades", ItemBuildFixture::Flags)
bool FItemGridPlacesTest::RunTest(const FString& Parameters)
{
	using namespace ItemGridDisplayTest;
	const FGrid Grid;
	FItemGridDisplay Display = Grid.Show();
	const FItemCellDisplay* BuiltIn = Display.FindCell(FHhAxialCoord(0, 0));
	TestTrue(TEXT("The slot's own pistol is shown"), BuiltIn && BuiltIn->bBuiltIn && BuiltIn->Ports.Num() == 1);
	TestTrue(TEXT("... with a place at its port"), FindPlace(Display, -1, 0) && FindPlace(Display, -1, 0)->Takes == TArray<FGameplayTag>{ Role(TEXT("Power")) });
	TestTrue(TEXT("Both slots by their roles"), Display.Slots.Num() == 2 && Display.Slots[1] == FItemSlotDisplay{ FHhAxialCoord(3, 0), Role(TEXT("Shield")) });

	const FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Ammo")), Port(EHexFace::BottomRight, TEXT("Radiator")) });
	const FItem Rockets(TEXT("Ammo"), { Port(EHexFace::BottomLeft, TEXT("Power")) });
	Grid.Put(Gun, 0, 0);
	Display = Grid.Show();
	TestNull(TEXT("The pistol is gone with its place"), FindPlace(Display, -1, 0));
	TestNotNull(TEXT("A place for ammo"), FindPlace(Display, 1, 0));

	Grid.Put(Rockets, 1, 0);
	Display = Grid.Show();
	TestNull(TEXT("A taken cell is no place"), FindPlace(Display, 1, 0));
	const FItemPlaceDisplay* Shared = FindPlace(Display, 0, 1);
	TestTrue(TEXT("One place at ports of two items takes both"), Shared && Shared->Takes.Num() == 2 && Shared->Takes.Contains(Role(TEXT("Power")))
		&& Shared->Takes.Contains(Role(TEXT("Radiator"))));

	const FItem Lone(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Ammo")) });
	Grid.Put(Lone, -2, 0);
	TestNull(TEXT("An item out of any slot offers no places"), FindPlace(Grid.Show(), -1, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemGridResourceTest, "TypicalShooter.Inventory.UI.Cell.ResourcePort", ItemBuildFixture::Flags)
bool FItemGridResourceTest::RunTest(const FString& Parameters)
{
	using namespace ItemGridDisplayTest;
	const FGrid Grid;
	FItemPort Takes;
	Takes.Resource = ItemTags::Item_Kind_Soul;
	const FItem Altar(TEXT("Weapon"), { Takes });
	Grid.Put(Altar, 0, 0);
	const FItemGridDisplay Display = Grid.Show();
	const FItemCellDisplay* Cell = Display.FindCell(FHhAxialCoord(0, 0));
	TestTrue(TEXT("The port shows the tag"), Cell && Cell->Ports.Num() == 1 && Cell->Ports[0] == FItemPortDisplay{ EHexFace::Right, ItemTags::Item_Kind_Soul, false });
	TestTrue(TEXT("... and so does its place"), FindPlace(Display, 1, 0) && FindPlace(Display, 1, 0)->Takes == TArray<FGameplayTag>{ ItemTags::Item_Kind_Soul });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemGridFitsTest, "TypicalShooter.Inventory.UI.Cell.WhereAnItemWorks", ItemBuildFixture::Flags)
bool FItemGridFitsTest::RunTest(const FString& Parameters)
{
	using namespace ItemGridDisplayTest;
	const FGrid Grid;
	const FItem Battery(TEXT("Power"), {});
	const FItem Shield(TEXT("Shield"), {});
	const UInventoryItem* BatteryItem = Grid.Put(Battery, 0, 3);
	const UInventoryItem* ShieldItem = Grid.Put(Shield, 0, -3);
	const FItemGridDisplay Display = Grid.Show();
	TestTrue(TEXT("A battery works at the pistol's port"), ItemGridDisplay::FindFits(Display, *BatteryItem) == TArray<FHhAxialCoord>{ FHhAxialCoord(-1, 0) });
	TestTrue(TEXT("A shield works in its slot"), ItemGridDisplay::FindFits(Display, *ShieldItem) == TArray<FHhAxialCoord>{ FHhAxialCoord(3, 0) });
	return true;
}

#endif
