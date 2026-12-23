// ALevelRoomsBuilder: the shop's offers (LevelStructures R9), at the counter's reward points (LevelGenerationRules B7).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "Loot/LootTable.h"
#include "Items/GameItemSettings.h"
#include "LevelGen/States/TileStateNeeds.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "LevelGen/Rooms/LevelShopOffer.h"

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
		const FRotator Yaw(0.f, 360.f * Slot / PerCell + HexFaces::StepDegrees / 2.f, 0.f);
		return Geometry.GetCellLocation(Cells[Index % Cells.Num()]) + Yaw.Vector() * (PerCell > 1 ? Geometry.TileSize * ULevelGenSettings::Get().ShopOfferSpread : 0.f);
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
	const ULevelShopStyle* Style = Biome->Rooms.ShopStyle;
	if (!Style)
	{
		return;
	}
	const ULevelShopStyle& Shop = *Style;
	FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelShop);
	TArray<FGoods> Goods;
	FInventoryItemManifest Item;
	if (RollItem(Biome->LootTable.Get(), GetLootLevel(), static_cast<int32>(Random.GetUnsignedInt()), Item))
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
	// The counter's reward points first (LevelGenerationRules B7); the rest spread over the shop's cells off the counter.
	TArray<FVector> Points;
	for (const TWeakObjectPtr<ULevelRewardPointComponent>& Point : CoreRewardPoints.FindRef(ShopBlock))
	{
		if (Point.IsValid())
		{
			Points.Add(Point->GetComponentLocation());
		}
	}
	TArray<FLevelCell> Cells = Layout.Blocks[ShopBlock].Cells.FilterByPredicate([this](const FLevelCell& Cell) { return !IsCoreCell(Cell); });
	Cells = Cells.IsEmpty() ? Layout.Blocks[ShopBlock].Cells : Cells;
	const int32 Rest = FMath::Max(0, Goods.Num() - Points.Num());
	for (int32 Index = 0; Index < Goods.Num(); ++Index)
	{
		const FTransform Transform(Points.IsValidIndex(Index) ? Points[Index] : GetOfferLocation(Geometry, Cells, Index - Points.Num(), Rest));
		UClass* Class = PickActorTile(ELevelTileRole::ShopOffer, Style, Index, TileStateNeeds::ForShopOffer());
		if (!Class)
		{
			return;
		}
		ALevelShopOffer* Offer = GetWorld()->SpawnActorDeferred<ALevelShopOffer>(Class, Transform, this);
		Offer->SetOffer(Goods[Index].Manifest, ShopPrices::Roll(*Goods[Index].Price, Random));
		Offer->FinishSpawning(Transform);
		ShopOffers.Add(Offer);
	}
}
