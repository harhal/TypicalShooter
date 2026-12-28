// What an item's ability reads, does and hears (ItemUpgrades R34-R37), and the numbers items remember.

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Tests/TestItemAbility.h"
#include "Weapons/WeaponHeatComponent.h"

namespace ItemAbilityTest
{
	using namespace ItemBuildFixture;

	/** Power 100, piercing; ports: power on the right, ammo on the left. */
	FItem MakeGun()
	{
		FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Power")), Port(EHexFace::Left, TEXT("Ammo")) });
		Gun.Own(TEXT("Power"), 100.f);
		Gun.Own(TEXT("MaxHeat"), 100.f);
		Gun.Build.Traits.AddTag(Trait(TEXT("Piercing")));
		return Gun;
	}

	FItem MakeBattery()
	{
		FItem Battery(TEXT("Power"), {});
		Battery.Give(TEXT("Power"), 50.f);
		return Battery;
	}

	/** Power 7 of its own and a power port on the left. */
	FItem MakeRockets()
	{
		FItem Rockets(TEXT("Ammo"), { Port(EHexFace::Left, TEXT("Power")) });
		Rockets.Own(TEXT("Power"), 7.f);
		return Rockets;
	}

	/** The built-in gun is the fixture's weapon; Give hands an item's ability to the owner. */
	struct FAbilityFixture : FBuildsFixture
	{
		UAbilitySystemComponent* Asc = nullptr;
		UWeaponHeatComponent* Heat = nullptr;

		FAbilityFixture() : FBuildsFixture(MakeGun())
		{
			Heat = NewObject<UWeaponHeatComponent>(Actor, TEXT("Heat"));
			Heat->RegisterComponent();
			Asc = NewObject<UAbilitySystemComponent>(Actor, TEXT("Abilities"));
			Asc->RegisterComponent();
			Asc->InitAbilityActorInfo(Actor, Actor);
		}

		UTestItemAbility* Give(UInventoryItem* Item) const
		{
			const FGameplayAbilitySpecHandle Handle = Asc->GiveAbility(FGameplayAbilitySpec(UTestItemAbility::StaticClass(), 1, INDEX_NONE, Item));
			return Cast<UTestItemAbility>(Asc->FindAbilitySpecFromHandle(Handle)->GetPrimaryInstance());
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemStateValuesTest, "TypicalShooter.Inventory.Core.ItemRemembersNumbers", ItemBuildFixture::Flags)
bool FItemStateValuesTest::RunTest(const FString& Parameters)
{
	InventoryCoreTest::FFixture F;
	UInventoryItem* Item = F.Add(FHhAxialCoord(0, 0));
	int32 NumItemEvents = 0;
	int32 NumInventoryEvents = 0;
	Item->GetStateChangedDelegate().AddLambda([&NumItemEvents] { ++NumItemEvents; });
	F.Inventory->GetItemStateChangedDelegate().AddLambda([&NumInventoryEvents](UInventoryComponent*, UInventoryItem*) { ++NumInventoryEvents; });

	TestEqual(TEXT("Nothing remembered"), Item->GetStateValue(TestItemTags::State), 0.f);
	Item->SetStateValue(TestItemTags::State, 3.f);
	Item->SetStateValue(TestItemTags::State, 5.f);
	TestEqual(TEXT("The last number counts"), Item->GetStateValue(TestItemTags::State), 5.f);
	TestTrue(TEXT("Every change is told by the item and by its inventory"), NumItemEvents == 2 && NumInventoryEvents == 2);
	Item->SetStateValue(TestItemTags::State, 5.f);
	TestEqual(TEXT("The same number is no change"), NumItemEvents, 2);

	UInventoryComponent* Container = F.MakeInventory();
	F.Inventory->TransferItem(Item, Container, FHhAxialCoord(1, 0));
	const UInventoryItem* Moved = Container->GetItemAt(FHhAxialCoord(1, 0));
	TestEqual(TEXT("It goes with the item to another inventory"), Moved ? Moved->GetStateValue(TestItemTags::State) : 0.f, 5.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAbilityBuildTest, "TypicalShooter.ItemBuild.AbilityApi.ReadsItsBuild", ItemBuildFixture::Flags)
bool FItemAbilityBuildTest::RunTest(const FString& Parameters)
{
	using namespace ItemAbilityTest;
	FAbilityFixture F;
	UInventoryItem* Gun = F.BaseOf(F.WeaponSlot);
	const UTestItemAbility* Ability = F.Give(Gun);
	UInventoryItem* Battery = F.Put(MakeBattery(), 1, 0);
	UInventoryItem* Rockets = F.Put(MakeRockets(), -1, 0);
	UInventoryItem* RocketsBattery = F.Put(MakeBattery(), -2, 0);

	TestTrue(TEXT("Knows its item"), Ability->GetItem() == Gun);
	TestEqual(TEXT("... and its slot"), Ability->GetItemSlot(), F.WeaponSlot);
	TestEqual(TEXT("A number with its upgrades"), Ability->GetItemProperty(Property(TEXT("Power"))), 150.f);
	TestTrue(TEXT("A trait"), Ability->HasItemTrait(Trait(TEXT("Piercing"))));
	TestTrue(TEXT("Upgrades by role: only the item's own ones"), Ability->GetUpgrades(Role(TEXT("Power"))) == TArray<UInventoryItem*>{ Battery });
	TestTrue(TEXT("... of another role"), Ability->GetUpgrades(Role(TEXT("Ammo"))) == TArray<UInventoryItem*>{ Rockets });
	TestEqual(TEXT("An upgrade's number with the upgrade's own upgrades"), Ability->GetUpgradeProperty(Rockets, Property(TEXT("Power"))), 57.f);
	TestEqual(TEXT("An item that is no upgrade of it has none"), Ability->GetUpgradeProperty(RocketsBattery, Property(TEXT("Power"))), 0.f);

	const UTestItemAbility* Stored = F.Give(Rockets);
	TestEqual(TEXT("An item outside the slots works in none"), Stored->GetItemSlot(), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("... and has no numbers"), Stored->GetItemProperty(Property(TEXT("Power"))), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAbilityInventoryTest, "TypicalShooter.ItemBuild.AbilityApi.ReadsTheInventory", ItemBuildFixture::Flags)
bool FItemAbilityInventoryTest::RunTest(const FString& Parameters)
{
	using namespace ItemAbilityTest;
	FAbilityFixture F;
	UInventoryItem* Gun = F.BaseOf(F.WeaponSlot);
	const UTestItemAbility* Ability = F.Give(Gun);
	UInventoryItem* Near = F.Put(MakeBattery(), 0, 1);
	UInventoryItem* Far = F.Put(MakeBattery(), -3, 0);
	UInventoryItem* StoredGun = F.Put(MakeGun(), 0, -2);

	TestTrue(TEXT("What works in a slot, the built-in item too"), Ability->GetItemInSlot(F.WeaponSlot) == Gun);
	TestNull(TEXT("Nothing works in an empty slot"), Ability->GetItemInSlot(F.ShieldSlot));
	TestTrue(TEXT("Neighbours of the slot"), Ability->GetNeighbors() == TArray<UInventoryItem*>{ Near });
	const TArray<UInventoryItem*> Batteries = Ability->FindItems(Role(TEXT("Power")));
	TestTrue(TEXT("Items by role"), Batteries.Num() == 2 && Batteries.Contains(Near) && Batteries.Contains(Far));
	TestTrue(TEXT("Items by trait"), Ability->FindItems(Trait(TEXT("Piercing"))) == TArray<UInventoryItem*>{ StoredGun });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAbilityCommandsTest, "TypicalShooter.ItemBuild.AbilityApi.Commands", ItemBuildFixture::Flags)
bool FItemAbilityCommandsTest::RunTest(const FString& Parameters)
{
	using namespace ItemAbilityTest;
	FAbilityFixture F;
	UTestItemAbility* Ability = F.Give(F.BaseOf(F.WeaponSlot));
	UInventoryItem* Battery = F.Put(MakeBattery(), 1, 0);

	TestTrue(TEXT("Heats its slot"), Ability->AddHeat(100.f));
	TestEqual(TEXT("... that one"), F.Heat->GetHeat(F.WeaponSlot), 100.f);
	TestFalse(TEXT("A jammed slot takes no heat"), Ability->AddHeat(1.f));
	TestTrue(TEXT("Remembers a number"), Ability->SetItemState(TestItemTags::State, 2.f));
	TestEqual(TEXT("... and reads it"), Ability->GetItemState(TestItemTags::State), 2.f);
	TestFalse(TEXT("Not without a key"), Ability->SetItemState(FGameplayTag(), 2.f));
	TestFalse(TEXT("The built-in item can't be consumed"), Ability->ConsumeItem(Ability->GetItem()));

	F.Actor->SetRole(ROLE_SimulatedProxy);
	TestFalse(TEXT("A client consumes nothing"), Ability->ConsumeItem(Battery));
	TestFalse(TEXT("... and remembers nothing"), Ability->SetItemState(TestItemTags::State, 9.f));
	F.Actor->SetRole(ROLE_Authority);
	TestTrue(TEXT("The server consumes an item"), Ability->ConsumeItem(Battery));
	TestEqual(TEXT("... it is gone"), F.Inventory->GetNumItems(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAbilityEventsTest, "TypicalShooter.ItemBuild.AbilityApi.Events", ItemBuildFixture::Flags)
bool FItemAbilityEventsTest::RunTest(const FString& Parameters)
{
	using namespace ItemAbilityTest;
	FAbilityFixture F;
	UInventoryItem* Gun = F.Put(MakeGun(), 0, 0);
	UTestItemAbility* Ability = F.Give(Gun);
	F.Put(MakeBattery(), 1, 0);
	TestEqual(TEXT("A new upgrade is told"), Ability->BuildChanges, 1);
	Ability->SetItemState(TestItemTags::State, 1.f);
	TestEqual(TEXT("A remembered number is told"), Ability->StateChanges, 1);

	F.Inventory->RemoveItem(Gun);
	TestEqual(TEXT("Out of its slot the item has no build to tell of"), Ability->BuildChanges, 1);
	F.Asc->ClearAllAbilities();
	TestEqual(TEXT("The end is told once"), Ability->Removals, 1);
	F.Put(MakeBattery(), 2, 0);
	Gun->SetStateValue(TestItemTags::State, 4.f);
	TestTrue(TEXT("Nothing is told after it"), Ability->BuildChanges == 1 && Ability->StateChanges == 1);
	return true;
}

#endif
