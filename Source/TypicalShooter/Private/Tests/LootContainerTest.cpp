// Tests for items containers filled from a loot table (LootGeneration R9).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Interaction/InteractionSettings.h"
#include "GameFramework/PlayerController.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemsContainer.h"
#include "LootTestFixture.h"
#include "Loot/LootTable.h"
#include "ShootingTestFixture.h"

namespace LootContainerTest
{
	using namespace LootTestFixture;

	ULootTable* PlainTable(const int32 Count)
	{
		ULootTable* Table = NewObject<ULootTable>();
		Table->ItemCount = FLootIntRange(Count, Count);
		FLootItemEntry& Entry = Table->Items.AddDefaulted_GetRef();
		Entry.Item = MakeItem();
		return Table;
	}

	AItemsContainer* SpawnContainer(UWorld& World, const ULootTable* Table, const int32 Level, const int32 Seed, const int32 HandMade = 0)
	{
		AItemsContainer* Container = World.SpawnActorDeferred<AItemsContainer>(AItemsContainer::StaticClass(), FTransform::Identity);
		Container->InventoryComponent->SetGridRadius(2); // 19 cells
		Container->LootTable = Table;
		Container->LootLevel = Level;
		Container->LootSeed = Seed;
		for (int32 Index = 0; Index < HandMade; ++Index)
		{
			Container->ItemsManifest.Add(FInstancedStruct::Make(FInventoryItemManifest()));
		}
		Container->FinishSpawning(FTransform::Identity);
		return Container;
	}

	/** What the first player of the world finds inside. */
	const UInventoryComponent* OpenByFirstPlayer(AItemsContainer& Container)
	{
		UWorld* World = Container.GetWorld();
		APlayerController* Player = World->GetFirstPlayerController();
		return Container.OpenFor(Player ? *Player : *World->SpawnActor<APlayerController>());
	}

	/** Seeds of the generated items, in placement order; hand-made items give -1. */
	TArray<int32> LootSeeds(const UInventoryComponent& Container)
	{
		TArray<int32> Seeds;
		for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Container.GetPlacedItems())
		{
			const FInventoryItemManifest* Manifest = Placed.Key ? Placed.Key->GetItemManifest() : nullptr;
			const FLootOrigin_ItemFragment* Origin = Manifest ? OriginOf(*Manifest) : nullptr;
			Seeds.Add(Origin ? Origin->Seed : -1);
		}
		return Seeds;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootContainerFillTest, "TypicalShooter.Loot.Container.Fill", LootTestFixture::Flags)
bool FLootContainerFillTest::RunTest(const FString& Parameters)
{
	using namespace LootContainerTest;
	const ShootingTest::FWorldFixture F(true);
	const ULootTable* Table = PlainTable(3);

	const UInventoryComponent* Container = OpenByFirstPlayer(*SpawnContainer(*F.World, Table, 7, 42, 2));
	TestEqual(TEXT("Hand-made items plus the table's items"), Container->GetNumItems(), 5);
	const TArray<int32> Seeds = LootSeeds(*Container);
	TestEqual(TEXT("Hand-made items stay"), Seeds.FilterByPredicate([](const int32 Seed) { return Seed == -1; }).Num(), 2);
	for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Container->GetPlacedItems())
	{
		const FLootOrigin_ItemFragment* Origin = OriginOf(*Placed.Key->GetItemManifest());
		if (Origin)
		{
			TestEqual(TEXT("Loot uses the container level"), Origin->Level, 7);
		}
	}

	const UInventoryComponent* Twin = OpenByFirstPlayer(*SpawnContainer(*F.World, Table, 7, 42, 2));
	TestEqual(TEXT("Same table, level and seed -> same items"), LootSeeds(*Twin), Seeds);

	const AItemsContainer* Plain = SpawnContainer(*F.World, nullptr, 7, 42, 2);
	TestEqual(TEXT("Without a table only hand-made items"), Plain->InventoryComponent->GetNumItems(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootContainerOverflowTest, "TypicalShooter.Loot.Container.Overflow", LootTestFixture::Flags)
bool FLootContainerOverflowTest::RunTest(const FString& Parameters)
{
	using namespace LootContainerTest;
	const ShootingTest::FWorldFixture F(true);
	AddExpectedMessage(TEXT("did not fit"), EAutomationExpectedMessageFlags::Contains, 1);

	const UInventoryComponent* Container = OpenByFirstPlayer(*SpawnContainer(*F.World, PlainTable(25), 1, 5));
	TestEqual(TEXT("Only as many items as there are cells"), Container->GetNumItems(), 19);

	const UInventoryComponent* RandomSeed = OpenByFirstPlayer(*SpawnContainer(*F.World, PlainTable(2), 1, 0));
	TestEqual(TEXT("Seed 0 still fills the container"), RandomSeed->GetNumItems(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootContainerLabelTest, "TypicalShooter.Loot.Container.Label", LootTestFixture::Flags)
bool FLootContainerLabelTest::RunTest(const FString& Parameters)
{
	using namespace LootContainerTest;
	const ShootingTest::FWorldFixture F(true);
	ULootTable* Table = PlainTable(1);
	for (const TCHAR* Name : { TEXT("Plain"), TEXT("Shiny") })
	{
		ULootRarity* Rarity = MakeRarity({});
		Rarity->DisplayName = FText::FromString(Name);
		Rarity->Color = Table->Rarities.IsEmpty() ? FLinearColor::Gray : FLinearColor::Blue;
		Table->Rarities.AddDefaulted_GetRef().Rarity = Rarity;
	}
	AItemsContainer* Container = SpawnContainer(*F.World, Table, 7, 42);
	Container->DisplayName = INVTEXT("Weapon crate");
	const FString Bare = UInteractionComponent::GetCandidateLabel(Container).ToString();
	TestTrue(TEXT("Rarities picked one by one: only the name: ") + Bare, Bare.EndsWith(TEXT("Weapon crate")));
	TestFalse(TEXT("... in the colour of any row"), UInteractionComponent::GetCandidateColor(Container).IsSet());

	Container->LootRarity = 1;
	const FString Label = UInteractionComponent::GetCandidateLabel(Container).ToString();
	TestTrue(TEXT("The name, the rarity and the level: ") + Label,
		Label.StartsWith(Bare) && Label.Contains(TEXT("Shiny")) && Label.Contains(TEXT("7")));
	TestEqual(TEXT("In the colour of the rarity"), UInteractionComponent::GetCandidateColor(Container).Get(FLinearColor::Black), FLinearColor::Blue);
	Container->LootRarity = 9;
	TestTrue(TEXT("A quality above the table's: its last rarity, like the items"), UInteractionComponent::GetCandidateLabel(Container).ToString().Contains(TEXT("Shiny")));

	for (const TCHAR* Name : { TEXT("LootLevel"), TEXT("LootRarity") })
	{
		const FProperty* Property = AItemsContainer::StaticClass()->FindPropertyByName(Name);
		TestTrue(FString(Name) + TEXT(" reaches the clients"), Property && Property->HasAnyPropertyFlags(CPF_Net));
	}
	return true;
}

#endif
