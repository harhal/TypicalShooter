// Tests for stacks (LootGeneration R20): equal items share a cell up to the limit of the item, on pickup, transfer and in loot.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/ItemTags.h"
#include "HhGridFunctions.h"
#include "InventoryStacks.h"
#include "Items/GameItemSettings.h"
#include "Shop/JunkItems.h"
#include "Shop/JunkPrice.h"
#include "Tests/InventoryTestFixture.h"
#include "UI/InventoryUISubsystem.h"

namespace InventoryStacksTest
{
	using InventoryCoreTest::CellA;
	using InventoryCoreTest::CellB;
	using InventoryCoreTest::CellC;

	constexpr int32 Limit = 5;

	FInventoryItemManifest Stackable(const TCHAR* Name)
	{
		FInventoryItemManifest Manifest = InventoryCoreTest::NamedManifest(Name);
		FStack_ItemFragment Stack;
		Stack.MaxCount = Limit;
		Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FStack_ItemFragment>(Stack));
		return Manifest;
	}

	UInventoryItem* Put(UInventoryComponent* Inventory, const TCHAR* Name, const int32 Count, const FHhAxialCoord& Cell)
	{
		UInventoryItem* Item = Inventory->AddItem(Stackable(Name), Cell);
		Item->SetItemCount(Count);
		return Item;
	}

	int32 CountAt(const UInventoryComponent* Inventory, const FHhAxialCoord& Cell)
	{
		const UInventoryItem* Item = Inventory->GetItemAt(Cell);
		return Item ? Item->GetItemCount() : 0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryStacksTransferTest, "TypicalShooter.Inventory.Stacks.Transfer", InventoryCoreTest::Flags)
bool FInventoryStacksTransferTest::RunTest(const FString& Parameters)
{
	using namespace InventoryStacksTest;
	InventoryCoreTest::FFixture F;
	UInventoryComponent* Player = F.MakeInventory();
	UInventoryItem* Bones = Put(F.Inventory, TEXT("Bone"), 4, CellA);
	Put(Player, TEXT("Bone"), 3, CellA);
	Put(Player, TEXT("Blood"), 2, CellB);

	TestTrue(TEXT("Onto a stack of the same"), F.Inventory->TransferItem(Bones, Player, CellA));
	TestEqual(TEXT("It is filled up"), CountAt(Player, CellA), Limit);
	TestEqual(TEXT("The rest stays where it was"), CountAt(F.Inventory, CellA), 2);
	TestFalse(TEXT("A full stack takes nothing"), F.Inventory->TransferItem(Bones, Player, CellA));
	TestEqual(TEXT("and is not swapped"), CountAt(F.Inventory, CellA), 2);

	TestTrue(TEXT("Onto another item"), F.Inventory->TransferItem(Bones, Player, CellB));
	TestTrue(TEXT("they swap whole"), CountAt(Player, CellB) == 2 && InventoryCoreTest::NameOf(F.Inventory->GetItemAt(CellA)) == TEXT("Blood"));
	TestEqual(TEXT("with their counts"), CountAt(F.Inventory, CellA), 2);

	Player->GetItemAt(CellA)->SetItemCount(1);
	TestTrue(TEXT("Within one inventory"), Player->TransferItem(Player->GetItemAt(CellB), Player, CellA));
	TestTrue(TEXT("a stack used up is gone"), CountAt(Player, CellA) == 3 && !Player->GetItemAt(CellB));
	TestTrue(TEXT("Onto itself nothing changes"), Player->TransferItem(Player->GetItemAt(CellA), Player, CellA) && CountAt(Player, CellA) == 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryStacksPickUpTest, "TypicalShooter.Inventory.Stacks.PickUp", InventoryCoreTest::Flags)
bool FInventoryStacksPickUpTest::RunTest(const FString& Parameters)
{
	using namespace InventoryStacksTest;
	InventoryCoreTest::FFixture F;
	UInventoryComponent* Player = F.MakeInventory();
	Put(Player, TEXT("Bone"), 4, CellB);
	Put(Player, TEXT("Bone"), 3, CellC);
	TestTrue(TEXT("Taken"), F.Inventory->TransferItemToFreeLocation(Put(F.Inventory, TEXT("Bone"), 5, CellA), Player));
	TestTrue(TEXT("Stacks with room first"), CountAt(Player, CellB) == Limit && CountAt(Player, CellC) == Limit);
	TestEqual(TEXT("The rest in a free cell"), CountAt(Player, CellA), 2);
	TestEqual(TEXT("Nothing left behind"), F.Inventory->GetNumItems(), 0);

	UInventoryComponent* Small = F.MakeInventory(0);
	Put(Small, TEXT("Bone"), 3, CellA);
	TestFalse(TEXT("No place for all of them"), F.Inventory->TransferItemToFreeLocation(Put(F.Inventory, TEXT("Bone"), 4, CellA), Small));
	TestTrue(TEXT("What fits is taken"), CountAt(Small, CellA) == Limit && CountAt(F.Inventory, CellA) == 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryStacksQuickTest, "TypicalShooter.Inventory.Stacks.QuickTransfer", InventoryCoreTest::Flags)
bool FInventoryStacksQuickTest::RunTest(const FString& Parameters)
{
	using namespace InventoryStacksTest;
	InventoryCoreTest::FFixture F;
	UInventoryComponent* Player = F.MakeInventory();
	UInventoryUISubsystem* UI = NewObject<UInventoryUISubsystem>(NewObject<ULocalPlayer>(GEngine));
	UI->SetNavigableContainers({F.Inventory, Player});
	Put(Player, TEXT("Bone"), 4, CellA);
	TestTrue(TEXT("Sent"), UI->QuickTransfer(Put(F.Inventory, TEXT("Bone"), 3, CellA)));
	TestTrue(TEXT("The stack is full, the rest in a free cell"), CountAt(Player, CellA) == Limit && CountAt(Player, UHhGridFunctions::MakeHexAxialCoordFromSpiral(1)) == 2);
	TestEqual(TEXT("Nothing left behind"), F.Inventory->GetNumItems(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryStacksUnitsTest, "TypicalShooter.Inventory.Stacks.Units", InventoryCoreTest::Flags)
bool FInventoryStacksUnitsTest::RunTest(const FString& Parameters)
{
	using namespace InventoryStacksTest;
	InventoryCoreTest::FFixture F;
	int32 Changes = 0;
	F.Inventory->GetItemStateChangedDelegate().AddLambda([&Changes](UInventoryComponent*, UInventoryItem*) { ++Changes; });
	for (int32 Index = 0; Index < Limit + 1; ++Index)
	{
		TestNotNull(TEXT("Added"), InventoryStacks::Add(*F.Inventory, Stackable(TEXT("Bone"))));
	}
	TestEqual(TEXT("A full stack and one more"), F.Inventory->GetNumItems(), 2);
	TestEqual(TEXT("Every unit put on a stack is reported"), Changes, Limit - 1);
	UInventoryItem* Stack = F.Inventory->GetItemAt(CellA);
	InventoryStacks::RemoveUnit(*F.Inventory, *Stack);
	TestEqual(TEXT("One unit less"), Stack->GetItemCount(), Limit - 1);
	UInventoryItem* Last = F.Inventory->GetItemAt(UHhGridFunctions::MakeHexAxialCoordFromSpiral(1));
	InventoryStacks::RemoveUnit(*F.Inventory, *Last);
	TestEqual(TEXT("The last unit takes the item away"), F.Inventory->GetNumItems(), 1);

	InventoryStacks::Add(*F.Inventory, InventoryCoreTest::NamedManifest(TEXT("Medkit")));
	InventoryStacks::Add(*F.Inventory, InventoryCoreTest::NamedManifest(TEXT("Medkit")));
	TestEqual(TEXT("Items without a limit do not stack"), F.Inventory->GetNumItems(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryStacksJunkTest, "TypicalShooter.Inventory.Stacks.Junk", InventoryCoreTest::Flags)
bool FInventoryStacksJunkTest::RunTest(const FString& Parameters)
{
	InventoryCoreTest::FFixture F;
	for (const FJunkKindOdds& Odds : GameItems::GetJunkOdds())
	{
		const FGameplayTag Kind = Odds.Kind;
		const FString Name = JunkItems::GetKindName(Kind).ToString();
		const int32 Before = F.Inventory->GetNumItems();
		UInventoryItem* First = InventoryStacks::Add(*F.Inventory, GameItems::MakeJunk(Kind));
		InventoryStacks::Add(*F.Inventory, GameItems::MakeJunk(Kind));
		const bool bAlone = Kind == ItemTags::Item_Kind_Battery || Kind == ItemTags::Item_Kind_Soul;
		TestEqual(Name + TEXT(": two of them, cells"), F.Inventory->GetNumItems() - Before, bAlone ? 2 : 1);
		const TArray<FJunkAmount> Price{{Kind, 2}};
		TestEqual(Name + TEXT(": a stack pays with every unit"), JunkPrice::PickPayment(Price, {First}).Num(), bAlone ? 0 : 2);
	}
	return true;
}

#endif
