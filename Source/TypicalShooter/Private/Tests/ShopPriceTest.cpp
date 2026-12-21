// Tests for shop prices in junk (LevelStructures R9, R10): whether some items pay a price, which of them to take, the
// price text.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryItem.h"
#include "Items/GameItemSettings.h"
#include "Shop/JunkItems.h"
#include "Shop/JunkPrice.h"
#include "Tests/InventoryTestFixture.h"

namespace ShopPriceTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	int32 CountKind(const TArray<UInventoryItem*>& Items, const EJunkKind Kind)
	{
		return Items.FilterByPredicate([Kind](const UInventoryItem* Item) { return JunkItems::GetKind(Item) == TOptional<EJunkKind>(Kind); }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopPriceTest, "TypicalShooter.Shop.Price", ShopPriceTest::Flags)
bool FShopPriceTest::RunTest(const FString& Parameters)
{
	using namespace ShopPriceTest;
	InventoryCoreTest::FFixture F;
	TArray<UInventoryItem*> Items;
	auto Add = [&](const FInventoryItemManifest& Manifest) { Items.Add(F.Inventory->AddItem(Manifest, FHhAxialCoord(Items.Num() - 2, 0))); };
	Add(GameItems::MakeJunk(EJunkKind::Scrap));
	Add(InventoryCoreTest::NamedManifest(TEXT("Medkit")));
	Add(GameItems::MakeJunk(EJunkKind::Scrap));
	Add(GameItems::MakeJunk(EJunkKind::Sulfur));
	Add(GameItems::MakeJunk(EJunkKind::Scrap));
	if (!TestEqual(TEXT("Fixture items placed"), Items.FilterByPredicate([](const UInventoryItem* Item) { return Item != nullptr; }).Num(), 5))
	{
		return false;
	}

	const TArray<FJunkAmount> Price{{EJunkKind::Scrap, 2}, {EJunkKind::Sulfur, 1}};
	TestTrue(TEXT("3 scrap + 1 sulfur pay 2 scrap + 1 sulfur"), JunkPrice::CanPay(Price, Items));
	const TArray<UInventoryItem*> Payment = JunkPrice::PickPayment(Price, Items);
	TestEqual(TEXT("Exactly the price is taken"), Payment.Num(), 3);
	TestEqual(TEXT("Two scrap"), CountKind(Payment, EJunkKind::Scrap), 2);
	TestEqual(TEXT("One sulfur"), CountKind(Payment, EJunkKind::Sulfur), 1);
	TestFalse(TEXT("Not the medkit"), Payment.Contains(Items[1]));

	const TArray<FJunkAmount> Gossip{{EJunkKind::Gossip, 2}};
	TestFalse(TEXT("No gossip, no deal"), JunkPrice::CanPay(Gossip, Items));
	TestTrue(TEXT("Nothing is taken when it cannot pay"), JunkPrice::PickPayment(Gossip, Items).IsEmpty());
	const TArray<FJunkAmount> TooMuch{{EJunkKind::Scrap, 4}};
	TestFalse(TEXT("3 scrap do not pay 4"), JunkPrice::CanPay(TooMuch, Items));
	const TArray<FJunkAmount> Split{{EJunkKind::Scrap, 2}, {EJunkKind::Scrap, 2}};
	TestFalse(TEXT("Amounts of one kind add up"), JunkPrice::CanPay(Split, Items));
	TestTrue(TEXT("An empty price is paid by nothing"), JunkPrice::CanPay({}, {}) && JunkPrice::PickPayment({}, Items).IsEmpty());

	TestEqual(TEXT("Price text"), JunkPrice::Describe(Price).ToString(),
		FString::Printf(TEXT("2 %s + 1 %s"), *JunkItems::GetKindName(EJunkKind::Scrap).ToString(), *JunkItems::GetKindName(EJunkKind::Sulfur).ToString()));
	return true;
}

#endif
