// ALevelRoomsBuilder: the shop's offers (LevelStructures R9), in the slots of the shop's tile (TileActor R13, R14).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "Loot/LootAreas.h"
#include "Loot/LootTable.h"
#include "Items/GameItemSettings.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "TypicalShooter.h"

namespace LevelRoomsBuilderShopImpl
{
	struct FGoods
	{
		FInventoryItemManifest Manifest;
		const FShopPriceRange* Price = nullptr;
	};

	/** The item on sale: the first non-junk item the table rolls. */
	bool RollItem(const ULootTable* Table, const int32 Level, const int32 Seed, const FGameplayTagContainer& ClosedRoles, FInventoryItemManifest& OutItem)
	{
		for (const FInventoryItemManifest& Item : Table ? Table->Roll(Level, Seed, INDEX_NONE, ClosedRoles) : TArray<FInventoryItemManifest>())
		{
			if (!Item.GetFragmentOfType<FJunk_ItemFragment>())
			{
				OutItem = Item;
				return true;
			}
		}
		return false;
	}

	/** What the shop sells, in the order of its slots: the item, the batteries, the soul. */
	TArray<FGoods> RollGoods(const ULevelBiome& Biome, const ULevelShopStyle& Shop, const int32 LootLevel, const FGameplayTagContainer& ClosedRoles,
		FRandomStream& Random)
	{
		TArray<FGoods> Goods;
		FInventoryItemManifest Item;
		if (RollItem(Biome.ShopLootTable.Get(), LootLevel, static_cast<int32>(Random.GetUnsignedInt()), ClosedRoles, Item))
		{
			Goods.Add({Item, &Shop.ItemPrice});
		}
		for (int32 Index = 0; Index < Shop.BatteryOffers; ++Index)
		{
			Goods.Add({GameItems::MakeBattery(), &Shop.BatteryPrice});
		}
		if (Shop.bSoulOffer)
		{
			Goods.Add({GameItems::MakeSoul(), &Shop.SoulPrice});
		}
		return Goods;
	}

	/** Never in units of the goods themselves. */
	TArray<FJunkAmount> RollPrice(const FGoods& Goods, FRandomStream& Random)
	{
		TArray<FJunkKindOdds> Kinds = GameItems::GetJunkOdds();
		if (const FJunk_ItemFragment* Junk = Goods.Manifest.GetFragmentOfType<FJunk_ItemFragment>())
		{
			Kinds.RemoveAll([Junk](const FJunkKindOdds& Odds) { return Odds.Kind == Junk->Kind; });
		}
		return ShopPrices::Roll(*Goods.Price, Kinds, Random);
	}

	/** The places for offers of Tile standing at Place, in the order of its slots. */
	TArray<FTransform> GetOfferPlaces(const ALevelCoreTileActor& Tile, const FTransform& Place)
	{
		TArray<FTransform> Places;
		for (const FLevelTileSlot& Slot : LevelSlots::Collect(Tile.GetClass()))
		{
			if (Slot.Accepts(ELevelSlotKind::ShopOffer))
			{
				Places.Add(Slot.Transform * Place);
			}
		}
		return Places;
	}
}

void ALevelRoomsBuilder::SetUpShop()
{
	using namespace LevelRoomsBuilderShopImpl;
	const int32 ShopBlock = Layout.Blocks.IndexOfByPredicate([](const FLevelBlock& Block) { return Block.Kind == ELevelRoomKind::Shop; });
	const ULevelShopStyle* Style = Biome->Rooms.ShopStyle;
	if (ShopBlock == INDEX_NONE || !Style)
	{
		return;
	}
	FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelShop);
	const TArray<FGoods> Goods = RollGoods(*Biome, *Style, GetLootLevel(), LootAreas::GetClosedRoles(*GetWorld()), Random);
	const FLevelCorePlacement* Tile = CorePlacements.FindByPredicate([ShopBlock](const FLevelCorePlacement& Placement) { return Placement.Block == ShopBlock; });
	const TArray<FTransform> Places = Tile ? GetOfferPlaces(*Cores[Tile->Core], GetCoreTransform(*Tile)) : TArray<FTransform>();
	if (Places.Num() < Goods.Num())
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("%s: the shop has %d goods but %d slots for them; the rest is not sold"),
			*Style->GetName(), Goods.Num(), Places.Num());
	}
	for (int32 Index = 0; Index < FMath::Min(Goods.Num(), Places.Num()); ++Index)
	{
		UClass* Class = PickSlotObject(ELevelSlotKind::ShopOffer, Style, Index);
		if (!Class)
		{
			return;
		}
		ALevelShopOffer* Offer = GetWorld()->SpawnActorDeferred<ALevelShopOffer>(Class, Places[Index], this);
		Offer->SetOffer(Goods[Index].Manifest, LevelRoomsBuilderShopImpl::RollPrice(Goods[Index], Random));
		Offer->FinishSpawning(Places[Index]);
		ShopOffers.Add(Offer);
	}
}
