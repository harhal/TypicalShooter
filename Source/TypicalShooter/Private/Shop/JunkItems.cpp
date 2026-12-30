#include "Shop/JunkItems.h"

#include "Algo/Transform.h"
#include "InventoryItem.h"
#include "Loot/LootRandom.h"
#include "Shop/ShopSettings.h"

FText JunkItems::GetKindName(const EJunkKind Kind)
{
	return GetDefault<UShopSettings>()->KindNames.FindRef(Kind);
}

TOptional<EJunkKind> JunkItems::GetKind(const UInventoryItem* Item)
{
	const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
	const FJunk_ItemFragment* Junk = Manifest ? Manifest->GetFragmentOfType<FJunk_ItemFragment>() : nullptr;
	return Junk ? TOptional<EJunkKind>(Junk->Kind) : TOptional<EJunkKind>();
}

int32 JunkItems::PickIndex(const TConstArrayView<FJunkKindOdds> Kinds, FRandomStream& Random, const TFunctionRef<bool(const FJunkKindOdds&)> IsAllowed)
{
	TArray<float> Weights;
	Algo::Transform(Kinds, Weights, [&IsAllowed](const FJunkKindOdds& Odds) { return IsAllowed(Odds) ? Odds.Weight : 0.f; });
	return LootRandom::PickWeightedIndex(Random, Weights);
}
