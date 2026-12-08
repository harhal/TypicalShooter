// ALevelRoomsBuilder: the shop's offers (LevelStructures R9).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "Loot/LootTable.h"
#include "PowerGrid/PowerSourceItems.h"
#include "Shop/LevelShopOffer.h"

namespace LevelRoomsBuilderShopImpl
{
	struct FGoods
	{
		FInventoryItemManifest Manifest;
		const FShopPriceRange* Price = nullptr;
	};

	/** The item on sale: the first non-junk item the table rolls. */
	bool RollItem(const ULootTable* Table, const int32 Level, const int32 Seed, FInventoryItemManifest& OutItem)
	{
		for (const FInventoryItemManifest& Item : Table ? Table->Roll(Level, Seed) : TArray<FInventoryItemManifest>())
		{
			if (!Item.GetFragmentOfType<FJunk_ItemFragment>())
			{
				OutItem = Item;
				return true;
			}
		}
		return false;
	}

	/** Offer Index of Count among Cells: cells in turn, spread round each cell's centre. */
	FVector GetOfferLocation(const FLevelRoomGeometry& Geometry, const TArray<FLevelCell>& Cells, const int32 Index, const int32 Count)
	{
		const int32 PerCell = FMath::DivideAndRoundUp(Count, Cells.Num());
		const int32 Slot = Index / Cells.Num();
		const FRotator Yaw(0.f, 360.f * Slot / PerCell + 30.f, 0.f);
		return Geometry.GetCellLocation(Cells[Index % Cells.Num()]) + Yaw.Vector() * (PerCell > 1 ? Geometry.TileSize * 0.25f : 0.f);
	}
}

void ALevelRoomsBuilder::SetUpShop()
{
	using namespace LevelRoomsBuilderShopImpl;
	const int32 ShopBlock = Layout.Blocks.IndexOfByPredicate([](const FLevelBlock& Block) { return Block.Kind == ELevelRoomKind::Shop; });
	if (ShopBlock == INDEX_NONE)
	{
		return;
	}
	const FLevelShopBiome& Shop = Biome->Rooms.Shop;
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelShop")))));
	TArray<FGoods> Goods;
	FInventoryItemManifest Item;
	if (RollItem(Shop.ItemTable ? Shop.ItemTable.Get() : Biome->LootTable.Get(), GetLootLevel(), static_cast<int32>(Random.GetUnsignedInt()), Item))
	{
		Goods.Add({Item, &Shop.ItemPrice});
	}
	for (int32 Index = 0; Index < Shop.BatteryOffers; ++Index)
	{
		Goods.Add({PowerSourceItems::MakeBattery(), &Shop.BatteryPrice});
	}
	if (Shop.bSoulOffer)
	{
		Goods.Add({PowerSourceItems::MakeSoul(), &Shop.SoulPrice});
	}
	UClass* Class = Shop.OfferClass.LoadSynchronous();
	Class = Class ? Class : ALevelShopOffer::StaticClass();
	for (int32 Index = 0; Index < Goods.Num(); ++Index)
	{
		const FTransform Transform(GetOfferLocation(Geometry, Layout.Blocks[ShopBlock].Cells, Index, Goods.Num()));
		ALevelShopOffer* Offer = GetWorld()->SpawnActorDeferred<ALevelShopOffer>(Class, Transform, this);
		Offer->SetOffer(Goods[Index].Manifest, ShopPrices::Roll(*Goods[Index].Price, Random));
		Offer->FinishSpawning(Transform);
		ShopOffers.Add(Offer);
	}
}
