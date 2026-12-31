// Every player finds their own loot in a container (LootGeneration R15 - R17).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InventoryAccess.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemsContainer.h"
#include "Loot/LootTable.h"
#include "LootTestFixture.h"
#include "PersonalContents.h"
#include "ShootingTestFixture.h"
#include "Tests/ItemBuildTestFixture.h"

namespace LootPersonalContentsTest
{
	constexpr int32 LootCount = 3;

	/** A weapon, a shield, both seeded by the roll. */
	ULootTable* MakeTable()
	{
		ULootTable* Table = NewObject<ULootTable>();
		Table->ItemCount = FLootIntRange(LootCount, LootCount);
		for (const TCHAR* Role : { TEXT("Weapon"), TEXT("Shield") })
		{
			UItemDefinition* Item = LootTestFixture::MakeItem();
			FItemBuild_ItemFragment Build;
			Build.Roles.AddTag(ItemBuildFixture::Role(Role));
			Item->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FItemBuild_ItemFragment>(Build));
			Table->Items.AddDefaulted_GetRef().Item = Item;
		}
		return Table;
	}

	AItemsContainer* SpawnContainer(UWorld& World, const ULootTable* Table, const int32 HandMade = 0)
	{
		AItemsContainer* Container = World.SpawnActorDeferred<AItemsContainer>(AItemsContainer::StaticClass(), FTransform::Identity);
		Container->InventoryComponent->SetGridRadius(2);
		Container->LootTable = Table;
		Container->LootSeed = 42;
		for (int32 Index = 0; Index < HandMade; ++Index)
		{
			Container->ItemsManifest.Add(FInstancedStruct::Make(FInventoryItemManifest()));
		}
		Container->FinishSpawning(FTransform::Identity);
		return Container;
	}

	/** A weapon slot and a shield one; OpenAreas are the player's. */
	APlayerController* SpawnPlayer(UWorld& World, const TArray<int32>& OpenAreas)
	{
		UInventorySlotLayout* Layout = NewObject<UInventorySlotLayout>();
		Layout->Radius = 3;
		Layout->Slots.SetNum(2);
		Layout->Slots[0].Role = ItemBuildFixture::Role(TEXT("Weapon"));
		Layout->Slots[1].Role = ItemBuildFixture::Role(TEXT("Shield"));
		Layout->Slots[1].Location = FHhAxialCoord(3, 0);
		APawn* Pawn = World.SpawnActor<APawn>();
		UInventoryComponent* Inventory = NewObject<UInventoryComponent>(Pawn);
		Inventory->RegisterComponent();
		Inventory->SetSlots(Layout, OpenAreas);
		APlayerController* Player = World.SpawnActor<APlayerController>();
		Player->Possess(Pawn);
		return Player;
	}

	TArray<int32> Seeds(const UInventoryComponent& Inventory)
	{
		TArray<int32> Result;
		for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Inventory.GetPlacedItems())
		{
			const FLootOrigin_ItemFragment* Origin = LootTestFixture::OriginOf(*Placed.Key->GetItemManifest());
			Result.Add(Origin ? Origin->Seed : INDEX_NONE);
		}
		return Result;
	}

	bool Holds(const UInventoryComponent& Inventory, const TCHAR* Role)
	{
		return Inventory.GetPlacedItems().ContainsByPredicate([Role](const TPair<UInventoryItem*, FHhAxialCoord>& Placed)
		{
			const FItemBuild_ItemFragment* Build = Placed.Key->GetItemManifest()->GetFragmentOfType<FItemBuild_ItemFragment>();
			return Build && Build->Roles.HasTagExact(ItemBuildFixture::Role(Role));
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootPersonalOwnTest, "TypicalShooter.Loot.Container.PersonalOwn", ItemBuildFixture::Flags)
bool FLootPersonalOwnTest::RunTest(const FString& Parameters)
{
	using namespace LootPersonalContentsTest;
	const ShootingTest::FWorldFixture F(true);
	const ULootTable* Table = MakeTable();
	APlayerController* First = SpawnPlayer(*F.World, { 0, 1 });
	APlayerController* Second = SpawnPlayer(*F.World, { 0, 1 });
	AItemsContainer* Container = SpawnContainer(*F.World, Table);
	TestNull(TEXT("Nothing is rolled before the first opening"), Container->GetInventoryFor(First));
	TestEqual(TEXT("Nor lies in the shared inventory"), Container->InventoryComponent->GetNumItems(), 0);

	UInventoryComponent* Own = Container->OpenFor(*First);
	UInventoryComponent* Other = Container->OpenFor(*Second);
	if (!TestTrue(TEXT("Each player has an inventory of their own"), Own && Other && Own != Other))
	{
		return false;
	}
	TestTrue(TEXT("... which is found later"), Container->GetInventoryFor(First) == Own && Container->GetInventoryFor(Second) == Other);
	TestEqual(TEXT("The whole roll for the first"), Own->GetNumItems(), LootCount);
	TestEqual(TEXT("... and for the second"), Other->GetNumItems(), LootCount);
	TestNotEqual(TEXT("Rolled apart"), Seeds(*Own), Seeds(*Other));
	TestEqual(TEXT("As big as the container"), Own->GetGridRadius(), 2);

	TestTrue(TEXT("A player may take from their own contents"), InventoryAccess::IsAllowed(*First, Own));
	TestFalse(TEXT("... not from another's"), InventoryAccess::IsAllowed(*First, Other));
	TestFalse(TEXT("... nor put things into the shared inventory nobody sees"), InventoryAccess::IsAllowed(*First, Container->InventoryComponent));

	const TArray<int32> Rolled = Seeds(*Own);
	Own->RemoveItem(Own->GetPlacedItems()[0].Key);
	TestTrue(TEXT("Opened again: the same place"), Container->OpenFor(*First) == Own);
	TestEqual(TEXT("... without new items"), Own->GetNumItems(), LootCount - 1);
	TestEqual(TEXT("The other's items are untouched"), Other->GetNumItems(), LootCount);

	const AActor* Contents = Own->GetOwner();
	TestTrue(TEXT("Only its player hears of it"), Contents->bOnlyRelevantToOwner && Contents->GetIsReplicated() && Contents->GetOwner() == First);

	TestEqual(TEXT("The same seed and player: the same items"), Seeds(*SpawnContainer(*F.World, Table)->OpenFor(*First)), Rolled);
	Container->Destroy();
	TestFalse(TEXT("The contents go with the container"), IsValid(Contents));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootPersonalAreasTest, "TypicalShooter.Loot.Container.PersonalAreas", ItemBuildFixture::Flags)
bool FLootPersonalAreasTest::RunTest(const FString& Parameters)
{
	using namespace LootPersonalContentsTest;
	const ShootingTest::FWorldFixture F(true);
	ULootTable* Table = MakeTable();
	Table->ItemCount = FLootIntRange(15, 15);
	APlayerController* Closed = SpawnPlayer(*F.World, { 0 });
	APlayerController* Open = SpawnPlayer(*F.World, { 0, 1 });
	AItemsContainer* Container = SpawnContainer(*F.World, Table);

	TestFalse(TEXT("No shield for the player whose slot is closed"), Holds(*Container->OpenFor(*Closed), TEXT("Shield")));
	TestTrue(TEXT("... though the other has it open and finds one"), Holds(*Container->OpenFor(*Open), TEXT("Shield")));

	Closed->GetPawn()->FindComponentByClass<UInventoryComponent>()->OpenArea(1);
	TestFalse(TEXT("An area opened later does not change what was rolled"), Holds(*Container->OpenFor(*Closed), TEXT("Shield")));
	TestTrue(TEXT("... but counts for the next container"), Holds(*SpawnContainer(*F.World, Table)->OpenFor(*Closed), TEXT("Shield")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootPersonalSharedTest, "TypicalShooter.Loot.Container.PersonalOrShared", ItemBuildFixture::Flags)
bool FLootPersonalSharedTest::RunTest(const FString& Parameters)
{
	using namespace LootPersonalContentsTest;
	const ShootingTest::FWorldFixture F(true);
	APlayerController* First = SpawnPlayer(*F.World, { 0 });
	APlayerController* Second = SpawnPlayer(*F.World, { 0 });

	AItemsContainer* Shared = SpawnContainer(*F.World, nullptr, 2);
	TestTrue(TEXT("Without a table everyone shares the container"),
		Shared->OpenFor(*First) == Shared->InventoryComponent && Shared->GetInventoryFor(Second) == Shared->InventoryComponent);
	TestEqual(TEXT("... with the hand-made items inside"), Shared->InventoryComponent->GetNumItems(), 2);

	AItemsContainer* Mixed = SpawnContainer(*F.World, MakeTable(), 2);
	TestEqual(TEXT("With a table the hand-made items are everyone's own too"), Mixed->OpenFor(*First)->GetNumItems(), LootCount + 2);
	TestEqual(TEXT("... for each player"), Mixed->OpenFor(*Second)->GetNumItems(), LootCount + 2);
	return true;
}

#endif
