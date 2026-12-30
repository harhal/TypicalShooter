// Tests for ALevelShopOffer in a bare world (LevelStructures R9, R10): junk on the full price turns into the goods,
// once; the rest stays.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "PowerGrid/PowerResourceFragment.h"
#include "InventoryStacks.h"
#include "Items/GameItemSettings.h"
#include "Shop/JunkItems.h"
#include "Shop/JunkPrice.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
#include "Tests/InventoryTestFixture.h"

namespace ShopOfferTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ALevelShopOffer* SpawnOffer(UWorld& World, const TArray<FJunkAmount>& Price, const FInventoryItemManifest& Goods, const FVector& Location)
	{
		const FTransform Transform(Location);
		ALevelShopOffer* Offer = World.SpawnActorDeferred<ALevelShopOffer>(TileTestContent::GetSlotPrefab(ELevelSlotKind::ShopOffer), Transform);
		Offer->SetOffer(Goods, Price);
		Offer->FinishSpawning(Transform);
		return Offer;
	}

	UInventoryItem* Put(const ALevelShopOffer& Offer, const FInventoryItemManifest& Manifest)
	{
		UInventoryComponent& Inventory = *Offer.InventoryComponent;
		const TOptional<FHhAxialCoord> Free = Inventory.FindFreeLocation();
		return Free.IsSet() ? Inventory.AddItem(Manifest, *Free) : nullptr;
	}

	int32 Count(const ALevelShopOffer& Offer, const TFunctionRef<bool(const UInventoryItem*)> Predicate)
	{
		int32 Result = 0;
		for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Offer.InventoryComponent->GetPlacedItems())
		{
			Result += Predicate(Placed.Key) ? 1 : 0;
		}
		return Result;
	}

	int32 CountJunk(const ALevelShopOffer& Offer, const EJunkKind Kind)
	{
		return Count(Offer, [Kind](const UInventoryItem* Item) { return JunkItems::GetKind(Item) == TOptional<EJunkKind>(Kind); });
	}

	int32 CountSouls(const ALevelShopOffer& Offer)
	{
		return Count(Offer, [](const UInventoryItem* Item) { return PowerResource::IsOfKind(Item, EPowerResourceKind::Soul); });
	}

	FString NameOf(ALevelShopOffer* Offer)
	{
		return IPlayerInteractive::Execute_GetInteractionName(Offer).ToString();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopOfferTest, "TypicalShooter.Shop.Offer", ShopOfferTest::Flags)
bool FShopOfferTest::RunTest(const FString& Parameters)
{
	using namespace ShopOfferTest;
	ShootingTest::FWorldFixture Fixture(true);
	const TArray<FJunkAmount> Price{{EJunkKind::Chrome, 2}, {EJunkKind::Sulfur, 1}};
	ALevelShopOffer* Offer = SpawnOffer(*Fixture.World, Price, GameItems::MakeSoul(), FVector::ZeroVector);
	TestTrue(TEXT("Offers replicate"), Offer->GetIsReplicated());
	TestEqual(TEXT("A small container"), Offer->InventoryComponent->GetGridRadius(), 1);
	TestTrue(TEXT("Empty at first"), Offer->InventoryComponent->GetPlacedItems().IsEmpty());
	TestTrue(TEXT("The name shows the goods"), NameOf(Offer).Contains(TEXT("Soul")));
	TestTrue(TEXT("The name shows the price"), NameOf(Offer).Contains(JunkPrice::Describe(Price).ToString()));

	Put(*Offer, GameItems::MakeJunk(EJunkKind::Chrome));
	Put(*Offer, InventoryCoreTest::NamedManifest(TEXT("Medkit")));
	Put(*Offer, GameItems::MakeJunk(EJunkKind::Chrome));
	TestFalse(TEXT("Not sold without the sulfur"), Offer->IsSold());
	TestEqual(TEXT("Nothing taken yet"), CountJunk(*Offer, EJunkKind::Chrome), 2);
	Put(*Offer, GameItems::MakeJunk(EJunkKind::Sulfur));
	TestTrue(TEXT("Sold on the full price"), Offer->IsSold());
	TestEqual(TEXT("The price is taken"), CountJunk(*Offer, EJunkKind::Chrome) + CountJunk(*Offer, EJunkKind::Sulfur), 0);
	TestEqual(TEXT("The goods are there"), CountSouls(*Offer), 1);
	TestEqual(TEXT("Other items stay"), Offer->InventoryComponent->GetPlacedItems().Num(), 2);
	TestTrue(TEXT("The name says sold"), NameOf(Offer).Contains(TEXT("sold")));

	Put(*Offer, GameItems::MakeJunk(EJunkKind::Chrome));
	Put(*Offer, GameItems::MakeJunk(EJunkKind::Chrome));
	Put(*Offer, GameItems::MakeJunk(EJunkKind::Sulfur));
	TestEqual(TEXT("Sold once: then a plain container"), CountJunk(*Offer, EJunkKind::Chrome), 2);
	TestEqual(TEXT("No second goods"), CountSouls(*Offer), 1);

	ALevelShopOffer* Battery = SpawnOffer(*Fixture.World, {{EJunkKind::Bone, 1}}, GameItems::MakeBattery(), FVector(500.f, 0.f, 0.f));
	Put(*Battery, GameItems::MakeJunk(EJunkKind::Chrome));
	Put(*Battery, GameItems::MakeJunk(EJunkKind::Bone));
	TestTrue(TEXT("Bone buys the battery"), Battery->IsSold());
	TestEqual(TEXT("Extra junk stays"), CountJunk(*Battery, EJunkKind::Chrome), 1);
	TestEqual(TEXT("Paid bone is gone"), CountJunk(*Battery, EJunkKind::Bone), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopOfferStackTest, "TypicalShooter.Shop.PaidFromStack", ShopOfferTest::Flags)
bool FShopOfferStackTest::RunTest(const FString& Parameters)
{
	using namespace ShopOfferTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelShopOffer* Offer = SpawnOffer(*Fixture.World, {{EJunkKind::Chrome, 3}}, GameItems::MakeSoul(), FVector::ZeroVector);
	const FInventoryItemManifest Chrome = GameItems::MakeJunk(EJunkKind::Chrome);
	UInventoryItem* Stack = InventoryStacks::Add(*Offer->InventoryComponent, Chrome);
	InventoryStacks::Add(*Offer->InventoryComponent, Chrome);
	TestFalse(TEXT("Two of three"), Offer->IsSold());
	TestTrue(TEXT("The caption counts the units"), Offer->GetCaption().Detail.ToString().Contains(TEXT("2/3")));
	Stack->SetItemCount(5);
	TestTrue(TEXT("A stack that grew pays"), Offer->IsSold());
	TestEqual(TEXT("Exactly the price is taken from it"), Stack->GetItemCount(), 2);
	TestEqual(TEXT("The goods are there"), CountSouls(*Offer), 1);
	return true;
}

#endif
