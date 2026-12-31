// What a carried item would change, before it is put down (ItemUpgrades R39a).

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryMove.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "UI/ItemInfo/ItemCompare.h"
#include "UI/ItemInfo/ItemInfoSettings.h"
#include "UI/ItemsContainer/ItemsContainer_Presenter.h"
#include "UI/Slate/InventoryGrid.h"
#include "UObject/StrongObjectPtr.h"

namespace ItemCompareTest
{
	using namespace ItemBuildFixture;

	FItem MakeGun(const float Damage)
	{
		FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Ammo")) });
		Gun.Own(TEXT("Damage"), Damage);
		return Gun;
	}

	FItem MakeShells(const float Damage)
	{
		FItem Shells(TEXT("Ammo"), {});
		Shells.Give(TEXT("Damage"), Damage);
		return Shells;
	}

	/** The built-in pistol hits for 3 and has 4 power. */
	struct FCompareFixture : FBuildsFixture
	{
		FCompareFixture() : FBuildsFixture(MakePistol()) {}

		static FItem MakePistol()
		{
			FItem Pistol = MakeGun(3.f);
			Pistol.Own(TEXT("Power"), 4.f);
			return Pistol;
		}

		TArray<FItemCompareBase> Preview(UInventoryItem* Item, const int32 Q, const int32 R) const
		{
			return ItemCompare::Preview({ Item, Inventory, Inventory, FHhAxialCoord(Q, R) });
		}
	};

	/** "10|15" of the only base; empty if there is no such row. */
	bool HasChange(const TArray<FItemCompareBase>& Changed, const TCHAR* Name, const TCHAR* Old, const TCHAR* New)
	{
		const FText& Shown = GetDefault<UItemBuildSettings>()->FindProperty(Property(Name))->Name;
		const FItemCompareRow* Row = Changed.Num() == 1
			? Changed[0].Rows.FindByPredicate([&Shown](const FItemCompareRow& Each) { return Each.Name.EqualTo(Shown); }) : nullptr;
		return Row && Row->Change.ToString().StartsWith(Old) && Row->Change.ToString().EndsWith(New);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemCompareUpgradeTest, "TypicalShooter.Inventory.UI.Compare.UpgradeChangesTheBase", ItemBuildFixture::Flags)
bool FItemCompareUpgradeTest::RunTest(const FString& Parameters)
{
	using namespace ItemCompareTest;
	const FCompareFixture F;
	F.Put(MakeGun(10.f), 0, 0);
	UInventoryItem* Shells = F.Put(MakeShells(5.f), 0, 3);
	TestTrue(TEXT("At the port: the damage grows"), HasChange(F.Preview(Shells, 1, 0), TEXT("Damage"), TEXT("10"), TEXT("15")));
	TestTrue(TEXT("Elsewhere: nothing changes"), F.Preview(Shells, -1, 0).IsEmpty());
	TestTrue(TEXT("Nothing has really moved"), F.Inventory->GetItemLocation(Shells) == FHhAxialCoord(0, 3));

	UInventoryItem* Better = F.Put(MakeShells(7.f), 1, 0);
	TestTrue(TEXT("In place of another upgrade"), HasChange(F.Preview(Shells, 1, 0), TEXT("Damage"), TEXT("17"), TEXT("15")));
	TestTrue(TEXT("Taken away from the port"), HasChange(F.Preview(Better, 0, -3), TEXT("Damage"), TEXT("17"), TEXT("10")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemCompareBaseTest, "TypicalShooter.Inventory.UI.Compare.AnotherBase", ItemBuildFixture::Flags)
bool FItemCompareBaseTest::RunTest(const FString& Parameters)
{
	using namespace ItemCompareTest;
	const FCompareFixture F;
	UInventoryItem* Gun = F.Put(MakeGun(10.f), 0, 0);
	const TArray<FItemCompareBase> Taken = F.Preview(Gun, 0, 3);
	TestTrue(TEXT("The built-in item takes over"), HasChange(Taken, TEXT("Damage"), TEXT("10"), TEXT("3")));
	TestTrue(TEXT("A property only one of them has"), HasChange(Taken, TEXT("Power"), *UItemInfoSettings::Get().NoValueText.ToString(), TEXT("4")));

	InventoryCoreTest::FFixture Container;
	UInventoryItem* Rifle = Container.Inventory->AddItem(Manifest(MakeGun(20.f)), FHhAxialCoord(0, 0));
	const TArray<FItemCompareBase> Swapped = ItemCompare::Preview({ Rifle, Container.Inventory, F.Inventory, FHhAxialCoord(0, 0) });
	TestTrue(TEXT("From a container"), HasChange(Swapped, TEXT("Damage"), TEXT("10"), TEXT("20")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryMoveLayoutTest, "TypicalShooter.Inventory.Core.LayoutAfterAMove", ItemBuildFixture::Flags)
bool FInventoryMoveLayoutTest::RunTest(const FString& Parameters)
{
	using namespace ItemCompareTest;
	using FLayout = TMap<UInventoryItem*, FHhAxialCoord>;
	const FCompareFixture F;
	InventoryCoreTest::FFixture Other;
	UInventoryItem* Gun = F.Put(MakeGun(1.f), 0, 0);
	UInventoryItem* Shells = F.Put(MakeShells(1.f), 1, 0);
	UInventoryItem* Rifle = Other.Inventory->AddItem(Manifest(MakeGun(2.f)), FHhAxialCoord(0, 1));
	const auto After = [](const FInventoryMove& Move, const UInventoryComponent* Inventory) 
	{
		FLayout Layout;
		for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Move.GetLayoutAfter(*Inventory))
		{
			Layout.Add(Placed.Key, Placed.Value);
		}
		return Layout;
	};

	const FLayout Swapped = After({ Gun, F.Inventory, F.Inventory, FHhAxialCoord(1, 0) }, F.Inventory);
	TestTrue(TEXT("Two items change places"), Swapped.Num() == 2 && Swapped.FindRef(Gun) == FHhAxialCoord(1, 0) && Swapped.FindRef(Shells) == FHhAxialCoord(0, 0));

	const FInventoryMove Between{ Rifle, Other.Inventory, F.Inventory, FHhAxialCoord(0, 0) };
	const FLayout Target = After(Between, F.Inventory);
	const FLayout Source = After(Between, Other.Inventory);
	TestTrue(TEXT("Between inventories: the target gets the item"), Target.Num() == 2 && Target.FindRef(Rifle) == FHhAxialCoord(0, 0) && !Target.Contains(Gun));
	TestTrue(TEXT("... the source gets the one that lay there"), Source.Num() == 1 && Source.Contains(Gun) && Source.FindRef(Gun) == FHhAxialCoord(0, 1));

	const FLayout Outside = After({ Gun, F.Inventory, F.Inventory, FHhAxialCoord(9, 0) }, F.Inventory);
	TestTrue(TEXT("Outside the grid nothing moves"), Outside.Num() == 2 && Outside.FindRef(Gun) == FHhAxialCoord(0, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemPointedCellTest, "TypicalShooter.Inventory.UI.PointedCellIsTold", ItemBuildFixture::Flags)
bool FItemPointedCellTest::RunTest(const FString& Parameters)
{
	using namespace ItemCompareTest;
	const FCompareFixture F;
	const TStrongObjectPtr<UItemsContainer_Presenter> Presenter(UItemsContainer_Presenter::CreatePresenter(F.Inventory));
	const TSharedRef<SInventoryGrid> Grid = SNew(SInventoryGrid);
	Presenter->SetView(Grid);
	TOptional<FHhAxialCoord> Told;
	int32 Times = 0;
	Presenter->OnCellPointed.AddLambda([&Told, &Times](const TOptional<FHhAxialCoord>& Cell) { Told = Cell; ++Times; });
	Grid->SetHoveredCell(FHhAxialCoord(1, 0));
	TestTrue(TEXT("The cell under the mouse, empty too"), Told == FHhAxialCoord(1, 0));
	Grid->SetHoveredCell(FHhAxialCoord(1, 0));
	TestEqual(TEXT("... once"), Times, 1);
	Grid->SetDropTargetCell(FHhAxialCoord(2, 0));
	TestTrue(TEXT("The cell under a dragged item comes first"), Told == FHhAxialCoord(2, 0));
	Grid->SetDropTargetCell({});
	Grid->SetHoveredCell({});
	TestFalse(TEXT("Nothing pointed at"), Told.IsSet());
	Presenter->SetView(nullptr);
	return true;
}

#endif
