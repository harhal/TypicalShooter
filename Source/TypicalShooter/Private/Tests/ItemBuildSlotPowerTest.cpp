// The base power is the slot's, not the item's, and grows with the slot's level (ItemUpgrades R46).

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ItemBuildSlotPowerTest
{
	using namespace ItemBuildFixture;

	FItem MakeGun()
	{
		FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Power")), Port(EHexFace::Left, TEXT("Ammo")) });
		Gun.Own(TEXT("Power"), 0.f);
		return Gun;
	}

	/** Its weapon slot gives 100 power, 150 and 200 after upgrades; the shield slot gives none. */
	struct FSuppliedFixture : FBuildsFixture
	{
		FSuppliedFixture() : FBuildsFixture(MakeGun())
		{
			UInventorySlotLayout* Layout = DuplicateObject(Inventory->GetSlotLayout(), GetTransientPackage());
			Layout->Slots[WeaponSlot].Supply.Property = Property(TEXT("Power"));
			Layout->Slots[WeaponSlot].Supply.Levels = { 100.f, 150.f, 200.f };
			Inventory->SetSlots(Layout, { WeaponSlot, ShieldSlot });
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlotPowerRootTest, "TypicalShooter.ItemBuild.SlotPower.CountsAsOwnNumber", ItemBuildFixture::Flags)
bool FSlotPowerRootTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildSlotPowerTest;
	const FItemSupply Supply{ Property(TEXT("Power")), 100.f };
	const auto Power = [](const FItemBuildValues& Values) { return Values.Get(Property(TEXT("Power"))); };
	const FItem Gun = MakeGun();
	FItem Battery(TEXT("Power"), {});
	Battery.Give(TEXT("Power"), 50.f);
	Battery.Give(TEXT("Power"), 0.5f, EItemContributionKind::Share);
	FItem Rockets(TEXT("Ammo"), {});
	Rockets.Own(TEXT("Power"), 10.f);

	TestEqual(TEXT("An item without power of its own has the slot's"), Power(SolveFrom({ Gun.At(0, 0) }, Supply)[0]), 100.f);
	const TArray<FItemBuildValues> Values = SolveFrom({ Gun.At(0, 0), Battery.At(1, 0), Rockets.At(-1, 0) }, Supply);
	TestEqual(TEXT("Upgrades add to it, shares count it in"), Power(Values[0]), 225.f);
	TestTrue(TEXT("An upgrade gets nothing from the slot"), Values.ContainsByPredicate([&Power](const FItemBuildValues& Each) { return Power(Each) == 10.f; }));
	const FItem Plain(TEXT("Weapon"), {});
	TestFalse(TEXT("An item that knows no power gets none"), SolveFrom({ Plain.At(0, 0) }, Supply)[0].Properties.Contains(Property(TEXT("Power"))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlotPowerLinkedTest, "TypicalShooter.ItemBuild.SlotPower.FeedsLinkedWeapons", ItemBuildFixture::Flags)
bool FSlotPowerLinkedTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildSlotPowerTest;
	// A chain of three guns to the right, a battery at the second one, the same gun as ammo of the first.
	FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Weapon")), Port(EHexFace::TopRight, TEXT("Power")), Port(EHexFace::Left, TEXT("Ammo")) });
	Gun.Own(TEXT("Power"), 0.f);
	FItem Battery(TEXT("Power"), {});
	Battery.Give(TEXT("Power"), 50.f);
	FItem Shell(TEXT("Ammo"), {});
	Shell.Own(TEXT("Power"), 0.f);
	const TArray<FItemBuildPlacement> Items = { Gun.At(0, 0), Gun.At(1, 0), Gun.At(2, 0), Battery.At(2, -1), Shell.At(-1, 0) };
	const TArray<FItemUpgradeNode> Nodes = ItemUpgradeTree::Build(Items, 0, Deep);
	const TArray<FItemBuildValues> Values = ItemBuildSolver::Solve(Items, Nodes, *GetDefault<UItemBuildSettings>(), { Property(TEXT("Power")), 100.f });
	const auto PowerOf = [&Nodes, &Values](const int32 Item)
	{
		const int32 Node = Nodes.IndexOfByPredicate([Item](const FItemUpgradeNode& Each) { return Each.Item == Item; });
		return Values.IsValidIndex(Node) ? Values[Node].Get(Property(TEXT("Power"))) : -1.f;
	};
	TestEqual(TEXT("The weapon in the slot"), PowerOf(0), 100.f);
	TestEqual(TEXT("A linked one has the slot's power too, and its own battery"), PowerOf(1), 150.f);
	TestEqual(TEXT("... which goes no further"), PowerOf(2), 100.f);
	TestEqual(TEXT("An upgrade that is no weapon has none"), PowerOf(4), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlotPowerLevelsTest, "TypicalShooter.ItemBuild.SlotPower.GrowsWithLevel", ItemBuildFixture::Flags)
bool FSlotPowerLevelsTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildSlotPowerTest;
	FSuppliedFixture F;
	TestEqual(TEXT("The slot feeds its built-in item"), F.PowerOf(F.WeaponSlot), 100.f);
	F.Put(MakeGun(), 0, 0);
	TestEqual(TEXT("... and the one that lies in it"), F.PowerOf(F.WeaponSlot), 100.f);

	TestTrue(TEXT("The slot is upgraded"), F.Builds->UpgradeSlot(F.WeaponSlot));
	TestEqual(TEXT("... at once"), F.PowerOf(F.WeaponSlot), 150.f);
	TestTrue(TEXT("... up to the last level"), F.Builds->UpgradeSlot(F.WeaponSlot));
	TestFalse(TEXT("... no further"), F.Builds->UpgradeSlot(F.WeaponSlot));
	TestEqual(TEXT("The last level"), F.PowerOf(F.WeaponSlot), 200.f);
	TestFalse(TEXT("A slot that gives nothing has no levels"), F.Builds->UpgradeSlot(F.ShieldSlot));
	TestFalse(TEXT("No such slot"), F.Builds->UpgradeSlot(INDEX_NONE));

	F.Builds->SetSlotLevels({});
	TestEqual(TEXT("Without levels it is as at the start"), F.PowerOf(F.WeaponSlot), 100.f);
	F.Builds->SetSlotLevels({ 1000 });
	TestEqual(TEXT("A level that does not exist is the last one"), F.PowerOf(F.WeaponSlot), 200.f);
	F.Builds->SetSlotLevels({ -5 });
	TestEqual(TEXT("... or the first one"), F.PowerOf(F.WeaponSlot), 100.f);
	return true;
}

#endif
