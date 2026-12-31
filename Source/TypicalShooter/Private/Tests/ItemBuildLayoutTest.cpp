// The slots of the character's inventory and the areas around them, in the project's layout asset (ItemUpgrades R1, R27).

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Abilities/GameplayAbility.h"
#include "Algo/Count.h"
#include "HhGridFunctions.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "Items/ItemDefinition.h"
#include "Misc/DataValidation.h"

namespace ItemBuildLayoutTest
{
	const UInventorySlotLayout* GetLayout() { return GetDefault<UItemBuildSettings>()->SlotLayout.LoadSynchronous(); }

	/** Cell turned by 60 degrees clockwise around the centre. */
	FHhAxialCoord Turn(const FHhAxialCoord& Cell) { return FHhAxialCoord(-Cell.CellCoord.Y, Cell.CellCoord.X + Cell.CellCoord.Y); }

	int32 CountRole(const UInventorySlotLayout& Layout, const TCHAR* Role)
	{
		return Algo::CountIf(Layout.Slots, [Role](const FInventorySlot& Slot) { return Slot.Role == ItemBuildFixture::Role(Role); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildLayoutSlotsTest, "TypicalShooter.ItemBuild.Layout.Slots", ItemBuildFixture::Flags)
bool FItemBuildLayoutSlotsTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildLayoutTest;
	const UInventorySlotLayout* Layout = GetLayout();
	if (!TestNotNull(TEXT("The project settings name a layout"), Layout))
	{
		return false;
	}
	TestEqual(TEXT("Three weapon slots"), CountRole(*Layout, TEXT("Weapon")), 3);
	for (const TCHAR* Role : { TEXT("Shield"), TEXT("Rebirth"), TEXT("Jump"), TEXT("Dodge") })
	{
		TestEqual(FString::Printf(TEXT("One %s slot"), Role), CountRole(*Layout, Role), 1);
	}
	const FInventorySlot* Centre = Layout->FindSlot(FHhAxialCoord(0, 0));
	TestTrue(TEXT("The central slot is a weapon's"), Centre && Centre->Role == ItemBuildFixture::Role(TEXT("Weapon")));
	TestTrue(TEXT("... open at the start"), Centre && Centre->bOpenAtStart);
	const FItemBuild_ItemFragment* Weapon = Centre && Centre->BuiltInItem
		? Centre->BuiltInItem->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	TestTrue(TEXT("... with a built-in weapon that attacks"), Weapon && Weapon->Ability);
	TestNull(TEXT("A cell next to it is an ordinary one"), Layout->FindSlot(FHhAxialCoord(1, 0)));
	for (const FInventorySlot& Slot : Layout->Slots)
	{
		TestEqual(TEXT("Every slot gives power"), Slot.Supply.Property, ItemBuildFixture::Property(TEXT("Power")));
		TestTrue(TEXT("... from the start"), Slot.Supply.Get(0).Value > 0.f);
		TestTrue(TEXT("... and more after an upgrade"), Slot.Supply.Get(1).Value > Slot.Supply.Get(0).Value);
	}
	FDataValidationContext Context;
	TestTrue(TEXT("The layout is valid"), Layout->IsDataValid(Context) != EDataValidationResult::Invalid);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildLayoutAreasTest, "TypicalShooter.ItemBuild.Layout.SevenEqualAreas", ItemBuildFixture::Flags)
bool FItemBuildLayoutAreasTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildLayoutTest;
	const UInventorySlotLayout* Layout = GetLayout();
	if (!TestNotNull(TEXT("The project settings name a layout"), Layout))
	{
		return false;
	}
	const int32 NumCells = UHhGridFunctions::GetHexSpiralLength(Layout->Radius);
	TMap<int32, int32> CellsInArea;
	bool bTurnsAlong = true;
	for (int32 Index = 0; Index < NumCells; ++Index)
	{
		const FHhAxialCoord Cell = UHhGridFunctions::MakeHexAxialCoordFromSpiral(Index);
		const int32 Area = Layout->GetArea(Cell);
		++CellsInArea.FindOrAdd(Area);
		const int32 Turned = Layout->GetArea(Turn(Cell));
		bTurnsAlong &= Layout->Slots.IsValidIndex(Area) && Layout->Slots.IsValidIndex(Turned)
			&& Turn(Layout->Slots[Area].Location) == Layout->Slots[Turned].Location;
	}
	TestEqual(TEXT("Seven areas, no cell outside them"), CellsInArea.Num(), 7);
	for (const TPair<int32, int32>& Area : CellsInArea)
	{
		TestEqual(FString::Printf(TEXT("Area %d has a seventh of the cells"), Area.Key), Area.Value * 7, NumCells);
	}
	TestTrue(TEXT("Every side is like the others"), bTurnsAlong);
	TestEqual(TEXT("Outside the inventory there is no area"), Layout->GetArea(FHhAxialCoord(Layout->Radius + 1, 0)), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildLayoutValidationTest, "TypicalShooter.ItemBuild.Layout.Validation", ItemBuildFixture::Flags)
bool FItemBuildLayoutValidationTest::RunTest(const FString& Parameters)
{
	const auto IsInvalid = [](const UInventorySlotLayout& Layout)
	{
		FDataValidationContext Context;
		return Layout.IsDataValid(Context) == EDataValidationResult::Invalid;
	};
	UInventorySlotLayout* Layout = NewObject<UInventorySlotLayout>();
	Layout->Radius = 1;
	TestTrue(TEXT("No slots"), IsInvalid(*Layout));
	Layout->Slots = { { FHhAxialCoord(0, 0), ItemBuildFixture::Role(TEXT("Weapon")) } };
	TestTrue(TEXT("No area is open at the start"), IsInvalid(*Layout));
	Layout->Slots[0].bOpenAtStart = true;
	TestFalse(TEXT("One slot is enough"), IsInvalid(*Layout));
	Layout->Slots.Add({ FHhAxialCoord(0, 0), ItemBuildFixture::Role(TEXT("Shield")) });
	TestTrue(TEXT("Two slots in one cell"), IsInvalid(*Layout));
	Layout->Slots[1].Location = FHhAxialCoord(2, 0);
	TestTrue(TEXT("A slot outside the inventory"), IsInvalid(*Layout));
	Layout->Slots[1] = { FHhAxialCoord(1, 0), FGameplayTag() };
	TestTrue(TEXT("A slot without a role"), IsInvalid(*Layout));

	Layout->Slots = { { FHhAxialCoord(0, 0), ItemBuildFixture::Role(TEXT("Weapon")), nullptr, true } };
	FInventorySlotSupply& Supply = Layout->Slots[0].Supply;
	Supply.Property = ItemBuildFixture::Property(TEXT("Power"));
	TestTrue(TEXT("A supply without levels"), IsInvalid(*Layout));
	Supply.Levels = { 100.f, 50.f };
	TestTrue(TEXT("An upgrade that takes power away"), IsInvalid(*Layout));
	Supply.Levels = { 100.f, 150.f };
	TestFalse(TEXT("A supply that grows"), IsInvalid(*Layout));
	Supply.Property = FGameplayTag();
	TestTrue(TEXT("Levels of nothing"), IsInvalid(*Layout));

	UItemDefinition* Pistol = NewObject<UItemDefinition>();
	Layout->Slots = { { FHhAxialCoord(0, 0), ItemBuildFixture::Role(TEXT("Weapon")), Pistol, true } };
	TestTrue(TEXT("A built-in item that can't work in its slot"), IsInvalid(*Layout));
	const ItemBuildFixture::FItem Gun(TEXT("Weapon"), {});
	Pistol->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FItemBuild_ItemFragment>(Gun.Build));
	TestFalse(TEXT("... and one that can"), IsInvalid(*Layout));
	return true;
}

#endif
