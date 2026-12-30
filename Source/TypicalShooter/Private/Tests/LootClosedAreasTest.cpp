// Loot leaves out the bases whose slot is closed (LootGeneration R15).

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InventoryComponent.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "InventoryItem.h"
#include "Items/ItemDefinition.h"
#include "ItemsContainer.h"
#include "Loot/LootAreas.h"
#include "Loot/LootSettings.h"
#include "Loot/LootTable.h"
#include "ShootingTestFixture.h"

namespace LootClosedAreasTest
{
	const UItemDefinition* MakeItem(const FGameplayTagContainer& Roles)
	{
		UItemDefinition* Item = NewObject<UItemDefinition>();
		FItemBuild_ItemFragment Build;
		Build.Roles = Roles;
		Item->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FItemBuild_ItemFragment>(Build));
		return Item;
	}

	ULootTable* MakeTable(const TArray<FGameplayTagContainer>& Items, const int32 Count = 1)
	{
		ULootTable* Table = NewObject<ULootTable>();
		Table->ItemCount = FLootIntRange(Count, Count);
		for (const FGameplayTagContainer& Roles : Items)
		{
			Table->Templates.AddDefaulted_GetRef().Template = MakeItem(Roles);
		}
		return Table;
	}

	FGameplayTagContainer Roles(const TArray<FGameplayTag>& Tags)
	{
		return FGameplayTagContainer::CreateFromArray(Tags);
	}

	void AddRoles(const FInventoryItemManifest& Item, FGameplayTagContainer& Found)
	{
		if (const FItemBuild_ItemFragment* Build = Item.GetFragmentOfType<FItemBuild_ItemFragment>())
		{
			Found.AppendTags(Build->Roles);
		}
	}

	FGameplayTagContainer RollRoles(const ULootTable& Table, const FGameplayTagContainer& Closed)
	{
		FGameplayTagContainer Found;
		for (int32 Seed = 0; Seed < 40; ++Seed)
		{
			for (const FInventoryItemManifest& Item : Table.Roll(1, Seed, INDEX_NONE, Closed))
			{
				AddRoles(Item, Found);
			}
		}
		return Found;
	}

	/** Two weapon slots and a shield one. */
	UInventorySlotLayout* MakeLayout()
	{
		UInventorySlotLayout* Layout = NewObject<UInventorySlotLayout>();
		Layout->Radius = 3;
		Layout->Slots.SetNum(3);
		Layout->Slots[0].Role = ItemBuildFixture::Role(TEXT("Weapon"));
		Layout->Slots[1].Role = ItemBuildFixture::Role(TEXT("Weapon"));
		Layout->Slots[1].Location = FHhAxialCoord(3, 0);
		Layout->Slots[2].Role = ItemBuildFixture::Role(TEXT("Shield"));
		Layout->Slots[2].Location = FHhAxialCoord(0, -3);
		return Layout;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootClosedAreasRollTest, "TypicalShooter.Loot.Table.ClosedAreas", ItemBuildFixture::Flags)
bool FLootClosedAreasRollTest::RunTest(const FString& Parameters)
{
	using namespace LootClosedAreasTest;
	const FGameplayTag Weapon = ItemBuildFixture::Role(TEXT("Weapon"));
	const FGameplayTag Shield = ItemBuildFixture::Role(TEXT("Shield"));
	const FGameplayTag Power = ItemBuildFixture::Role(TEXT("Power"));
	const ULootTable* Table = MakeTable({ Roles({ Weapon }), Roles({ Shield }), Roles({ Power }) });

	TestTrue(TEXT("Nothing closed: everything comes up"), RollRoles(*Table, {}).HasAllExact(Roles({ Weapon, Shield, Power })));
	const FGameplayTagContainer Found = RollRoles(*Table, Roles({ Shield }));
	TestFalse(TEXT("No shield while its slot is closed"), Found.HasTagExact(Shield));
	TestTrue(TEXT("The others take its place"), Found.HasAllExact(Roles({ Weapon, Power })));
	TestEqual(TEXT("... and the count stays"), MakeTable({ Roles({ Weapon }), Roles({ Shield }) }, 5)->Roll(1, 3, INDEX_NONE, Roles({ Shield })).Num(), 5);

	const ULootTable* Mixed = MakeTable({ Roles({ Shield, Power }) });
	TestTrue(TEXT("A base that is an upgrade too stays"), RollRoles(*Mixed, Roles({ Shield })).HasTagExact(Shield));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootClosedAreasFallbackTest, "TypicalShooter.Loot.Table.FallbackWhenAllIsClosed", ItemBuildFixture::Flags)
bool FLootClosedAreasFallbackTest::RunTest(const FString& Parameters)
{
	using namespace LootClosedAreasTest;
	const FGameplayTag Shield = ItemBuildFixture::Role(TEXT("Shield"));
	const FGameplayTag Power = ItemBuildFixture::Role(TEXT("Power"));
	ULootTable* Fallback = MakeTable({ Roles({ Power }) }, 2);
	const TGuardValue<TSoftObjectPtr<ULootTable>> Guard(GetMutableDefault<ULootSettings>()->FallbackTable, TSoftObjectPtr<ULootTable>(Fallback));

	const ULootTable* Gear = MakeTable({ Roles({ Shield }) });
	TestTrue(TEXT("Open: the table's own items"), RollRoles(*Gear, {}) == Roles({ Shield }));
	TestTrue(TEXT("All closed: the fallback's items"), RollRoles(*Gear, Roles({ Shield })) == Roles({ Power }));
	TestEqual(TEXT("... as many as it gives"), Gear->Roll(1, 7, INDEX_NONE, Roles({ Shield })).Num(), 2);
	TestEqual(TEXT("A table without items stays empty"), NewObject<ULootTable>()->Roll(1, 7, INDEX_NONE, Roles({ Shield })).Num(), 0);
	TestEqual(TEXT("The fallback has no fallback"), Fallback->Roll(1, 7, INDEX_NONE, Roles({ Power })).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootClosedAreasRolesTest, "TypicalShooter.Loot.Areas.ClosedRoles", ItemBuildFixture::Flags)
bool FLootClosedAreasRolesTest::RunTest(const FString& Parameters)
{
	using namespace LootClosedAreasTest;
	const UInventorySlotLayout* Layout = MakeLayout();
	TestTrue(TEXT("One open slot of a role is enough"), Layout->GetClosedRoles({ 1 }) == Roles({ ItemBuildFixture::Role(TEXT("Shield")) }));
	TestTrue(TEXT("Everything open"), Layout->GetClosedRoles({ 0, 1, 2 }).IsEmpty());

	UInventoryComponent* First = NewObject<UInventoryComponent>();
	UInventoryComponent* Second = NewObject<UInventoryComponent>();
	First->SetSlots(Layout, { 0 });
	Second->SetSlots(Layout, { 0, 2 });
	TestTrue(TEXT("Closed for the only player"), LootAreas::GetClosedRoles({ First }) == Roles({ ItemBuildFixture::Role(TEXT("Shield")) }));
	TestTrue(TEXT("Open for one of the group is open"), LootAreas::GetClosedRoles({ First, Second }).IsEmpty());
	TestTrue(TEXT("An inventory without slots closes nothing"), LootAreas::GetClosedRoles({ NewObject<UInventoryComponent>() }).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootClosedAreasContainerTest, "TypicalShooter.Loot.Container.ClosedAreas", ItemBuildFixture::Flags)
bool FLootClosedAreasContainerTest::RunTest(const FString& Parameters)
{
	using namespace LootClosedAreasTest;
	const ShootingTest::FWorldFixture F(true);
	const ULootTable* Table = MakeTable({ Roles({ ItemBuildFixture::Role(TEXT("Shield")) }), Roles({ ItemBuildFixture::Role(TEXT("Power")) }) }, 15);
	const auto RolesInside = [&F, Table]()
	{
		AItemsContainer* Container = F.World->SpawnActorDeferred<AItemsContainer>(AItemsContainer::StaticClass(), FTransform::Identity);
		Container->InventoryComponent->SetGridRadius(2);
		Container->LootTable = Table;
		Container->LootSeed = 5;
		Container->FinishSpawning(FTransform::Identity);
		FGameplayTagContainer Found;
		for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Container->GetPlacedItems())
		{
			AddRoles(*Placed.Key->GetItemManifest(), Found);
		}
		return Found;
	};
	TestTrue(TEXT("Nobody is here yet: only what is open at the start"), RolesInside() == Roles({ ItemBuildFixture::Role(TEXT("Power")) }));

	APawn* Pawn = F.World->SpawnActor<APawn>();
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>(Pawn);
	Inventory->RegisterComponent();
	Inventory->SetSlots(MakeLayout(), { 0 });
	F.World->SpawnActor<APlayerController>()->Possess(Pawn);
	TestTrue(TEXT("The player's shield slot is closed"), RolesInside() == Roles({ ItemBuildFixture::Role(TEXT("Power")) }));
	Inventory->OpenArea(2);
	TestTrue(TEXT("Open: the shield comes"), RolesInside().HasTagExact(ItemBuildFixture::Role(TEXT("Shield"))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootClosedAreasContentTest, "TypicalShooter.Loot.Content.FallbackFitsEveryone", ItemBuildFixture::Flags)
bool FLootClosedAreasContentTest::RunTest(const FString& Parameters)
{
	const ULootTable* Fallback = GetDefault<ULootSettings>()->FallbackTable.LoadSynchronous();
	const UInventorySlotLayout* Layout = GetDefault<UItemBuildSettings>()->SlotLayout.LoadSynchronous();
	if (!TestNotNull(TEXT("There is a fallback table"), Fallback) || !TestNotNull(TEXT("There are slots"), Layout))
	{
		return false;
	}
	TestFalse(TEXT("It gives something"), Fallback->Templates.IsEmpty());
	const FGameplayTagContainer SlotRoles = Layout->GetClosedRoles({});
	for (const FLootTemplateEntry& Entry : Fallback->Templates)
	{
		const FItemBuild_ItemFragment* Build = Entry.Template ? Entry.Template->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		TestTrue(GetNameSafe(Entry.Template) + TEXT(" is of use with every slot closed"), Build && !SlotRoles.HasAllExact(Build->Roles));
	}
	return true;
}

#endif
