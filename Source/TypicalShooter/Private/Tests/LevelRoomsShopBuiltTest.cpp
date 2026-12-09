// Tests for the shop the rooms builder sets up (LevelStructures R9): an item, batteries and a soul on offer in the shop
// room, prices from the biome's ranges, server only, gone on a rebuild.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "LootTestFixture.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Loot/LootTable.h"
#include "PowerGrid/PowerResourceFragment.h"
#include "Shop/LevelShopOffer.h"

namespace LevelRoomsShopBuiltTest
{
	ULevelBiome* MakeBiome()
	{
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		const TSoftClassPtr<AActor> Piece(AStaticMeshActor::StaticClass());
		Biome->Rooms.Floor = Piece;
		Biome->Rooms.Ramp = Piece;
		Biome->Rooms.Wall = Piece;
		Biome->Rooms.Doorway = Piece;
		Biome->Rooms.Stripe = Piece;
		Biome->Rooms.DoorStripe = Piece;
		Biome->Rooms.Chamfer = Piece;
		ULootTable* Table = NewObject<ULootTable>(Biome);
		Table->ItemCount = FLootIntRange(1, 1);
		Table->JunkCount = FLootIntRange(2, 2);
		Table->Templates.AddDefaulted_GetRef().Template = LootTestFixture::MakeTemplate(EPowerItemType::Connector, {}, true);
		Biome->LootTable = Table;
		return Biome;
	}

	ALevelRoomsBuilder* SpawnBuilder(UWorld& World, const ULevelBiome* Biome, const bool bGenerate)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->bGenerateOnBeginPlay = bGenerate;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	int32 Units(const TArray<FJunkAmount>& Price)
	{
		int32 Total = 0;
		for (const FJunkAmount& Amount : Price)
		{
			Total += Amount.Count;
		}
		return Total;
	}

	bool InRange(const TArray<FJunkAmount>& Price, const FShopPriceRange& Range)
	{
		return Units(Price) >= Range.MinUnits && Units(Price) <= Range.MaxUnits;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShopBuiltTest, "TypicalShooter.LevelRooms.ShopBuilt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsShopBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsShopBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Biome = MakeBiome();
	ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, Biome, true);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const FLevelShopBiome& Shop = Biome->Rooms.Shop;
	const int32 ShopBlock = Layout.Blocks.IndexOfByPredicate([](const FLevelBlock& Block) { return Block.Kind == ELevelRoomKind::Shop; });
	if (!TestNotEqual(TEXT("The level has a shop"), ShopBlock, int32(INDEX_NONE))
		|| !TestEqual(TEXT("An item, the batteries and a soul on offer"), Builder->GetShopOffers().Num(), 1 + Shop.BatteryOffers + 1))
	{
		return false;
	}
	int32 Items = 0, Batteries = 0, Souls = 0;
	for (const ALevelShopOffer* Offer : Builder->GetShopOffers())
	{
		const FString Where = Offer->GetName();
		TestTrue(Where + TEXT(": in the shop"), Layout.Blocks[ShopBlock].Cells.Contains(Builder->GetGeometry().FindCell(Offer->GetActorLocation())));
		TestFalse(Where + TEXT(": not sold"), Offer->IsSold());
		TestTrue(Where + TEXT(": empty"), Offer->InventoryComponent->GetPlacedItems().IsEmpty());
		const FPowerResource_ItemFragment* Resource = Offer->GetGoods().GetFragmentOfType<FPowerResource_ItemFragment>();
		if (!Resource)
		{
			++Items;
			TestNull(Where + TEXT(": the item is no junk"), Offer->GetGoods().GetFragmentOfType<FJunk_ItemFragment>());
			TestTrue(Where + TEXT(": item price"), InRange(Offer->GetPrice(), Shop.ItemPrice));
		}
		else if (Resource->Kind == EPowerResourceKind::Battery)
		{
			++Batteries;
			TestTrue(Where + TEXT(": battery price"), InRange(Offer->GetPrice(), Shop.BatteryPrice));
		}
		else
		{
			++Souls;
			TestTrue(Where + TEXT(": soul price"), InRange(Offer->GetPrice(), Shop.SoulPrice));
		}
	}
	TestEqual(TEXT("One item"), Items, 1);
	TestEqual(TEXT("The batteries"), Batteries, Shop.BatteryOffers);
	TestEqual(TEXT("One soul"), Souls, 1);
	const FVector First = Builder->GetShopOffers()[0]->GetActorLocation();
	TestTrue(TEXT("Offers stand apart"), FVector::Dist(First, Builder->GetShopOffers()[1]->GetActorLocation()) > 100.f);

	ALevelRoomsBuilder* Client = SpawnBuilder(*Fixture.World, nullptr, false);
	Client->ApplyBuildInfo(Builder->GetBuildInfo());
	TestTrue(TEXT("Clients spawn no offers (they are replicated)"), Client->GetShopOffers().IsEmpty());
	Client->Destroy();

	TWeakObjectPtr<ALevelShopOffer> Old = Builder->GetShopOffers()[0];
	Builder->GenerateAndBuild(Layout.Seed + 1);
	TestFalse(TEXT("A rebuild removes the old offers"), Old.IsValid());
	return true;
}

#endif
