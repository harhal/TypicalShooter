// A shop's offers are slot objects of its style's set, not tiles (TileActor R13).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/IAssetRegistry.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "LevelGen/States/TileStateNeeds.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopOfferSlotObjectsTest, "TypicalShooter.Shop.OfferSlotObjects",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FShopOfferSlotObjectsTest::RunTest(const FString& Parameters)
{
	TArray<FAssetData> Styles;
	IAssetRegistry::GetChecked().GetAssetsByClass(ULevelShopStyle::StaticClass()->GetClassPathName(), Styles, true);
	TestFalse(TEXT("There are shop styles"), Styles.IsEmpty());
	for (const FAssetData& Asset : Styles)
	{
		const FString Name = Asset.AssetName.ToString();
		const ULevelShopStyle* Style = Cast<ULevelShopStyle>(Asset.GetAsset());
		const ULevelTileSet* Set = Style ? Style->TileSet.Get() : nullptr;
		if (!TestNotNull(Name + TEXT(": a tile set"), Set))
		{
			continue;
		}
		const ULevelSlotObject* Offer = LevelSlotObjects::Pick(*Set, ELevelSlotKind::ShopOffer, 1, TileStateNeeds::ForSlotObject(ELevelSlotKind::ShopOffer));
		if (TestNotNull(Name + TEXT(": an offer among the slot objects"), Offer))
		{
			const UClass* Class = Offer->Prefab.LoadSynchronous();
			TestTrue(Name + TEXT(": ... of the offers' class"), Class && Class->IsChildOf<ALevelShopOffer>());
		}
		const FLevelTileSetRole* Shops = Set->FindRole(ELevelTileRole::Shop);
		TestTrue(Name + TEXT(": a tile for the smallest shop, one cell with its door"), Shops && Shops->Entries.ContainsByPredicate([](const FLevelTileSetEntry& Entry)
		{
			const ALevelCoreTileActor* Tile = Cast<ALevelCoreTileActor>(Entry.LoadTile());
			return Entry.IsUsable() && Tile && Tile->Cells.Num() <= 1 && Tile->bAllowsDoorCells;
		}));
		for (const TSoftClassPtr<ALevelTileActor>& Tile : Set->GetTiles())
		{
			const UClass* Class = Tile.LoadSynchronous();
			TestFalse(Name + TEXT(": no offer among the tiles"), Class && Class->IsChildOf<ALevelShopOffer>());
		}
	}
	return true;
}

#endif
