#include "Loot/LootTable.h"

#include "Difficulty/DifficultyLevelSettings.h"
#include "Items/ItemDefinition.h"
#include "Loot/LootGenerator.h"
#include "Random/WeightedRandom.h"
#include "Loot/LootSettings.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "Items/GameItemSettings.h"

namespace LootTablePrivate
{
	bool IsClosed(const UItemDefinition& Item, const FGameplayTagContainer& ClosedRoles)
	{
		const FItemBuild_ItemFragment* Build = Item.Manifest.GetFragmentOfType<FItemBuild_ItemFragment>();
		return Build && !Build->Roles.IsEmpty() && ClosedRoles.HasAllExact(Build->Roles);
	}

	TArray<float> ItemWeights(const ULootTable& Table, const FGameplayTagContainer& ClosedRoles)
	{
		TArray<float> Weights;
		for (const FLootItemEntry& Entry : Table.Items)
		{
			Weights.Add(Entry.Item && !IsClosed(*Entry.Item, ClosedRoles) ? Entry.Weight : 0.f);
		}
		return Weights;
	}

	TArray<float> RarityWeights(const ULootTable& Table, const int32 Level)
	{
		TArray<float> Weights;
		for (const FLootRarityEntry& Entry : Table.Rarities)
		{
			Weights.Add(Entry.Rarity ? Entry.GetWeight(Level) : 0.f);
		}
		return Weights;
	}

	bool HasWeight(const TArray<float>& Weights)
	{
		return Weights.ContainsByPredicate([](const float Weight) { return Weight > 0.f; });
	}
}

float FLootRarityEntry::GetWeight(const int32 Level) const
{
	const FRichCurve* Curve = WeightByLevel.GetRichCurveConst();
	return Curve && Curve->GetNumKeys() > 0 ? Curve->Eval(static_cast<float>(DifficultyLevel::Clamp(Level))) : 1.f;
}

const ULootRarity* ULootTable::GetRarity(const int32 Rank) const
{
	return Rank == INDEX_NONE || Rarities.IsEmpty() ? nullptr : Rarities[FMath::Clamp(Rank, 0, Rarities.Num() - 1)].Rarity.Get();
}

void ULootTable::AddJunk(const int32 Seed, TArray<FInventoryItemManifest>& Rolled) const
{
	FRandomStream Stream(HashCombine(GetTypeHash(Seed), GetTypeHash(FStringView(GET_MEMBER_NAME_STRING_CHECKED(ULootTable, JunkCount)))));
	const int32 Count = JunkCount.Roll(Stream, 1.f);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Rolled.Add(GameItems::PickJunk(Stream));
	}
}

TArray<FInventoryItemManifest> ULootTable::Roll(const int32 Level, const int32 Seed, const int32 ForcedRarity,
	const FGameplayTagContainer& ClosedRoles) const
{
	using namespace LootTablePrivate;
	const bool bAllClosed = HasWeight(ItemWeights(*this, {})) && !HasWeight(ItemWeights(*this, ClosedRoles));
	const ULootTable* Fallback = bAllClosed ? GetDefault<ULootSettings>()->FallbackTable.LoadSynchronous() : nullptr;
	TArray<FInventoryItemManifest> Rolled = (Fallback ? Fallback : this)->RollItems(Level, Seed, ForcedRarity, ClosedRoles);
	AddJunk(Seed, Rolled);
	return Rolled;
}

TArray<FInventoryItemManifest> ULootTable::RollItems(const int32 Level, const int32 Seed, const int32 ForcedRarity,
	const FGameplayTagContainer& ClosedRoles) const
{
	using namespace LootTablePrivate;
	FRandomStream Stream(Seed);
	const int32 ClampedLevel = DifficultyLevel::Clamp(Level);
	const TArray<float> Weights = ItemWeights(*this, ClosedRoles);
	const TArray<float> RarityPicks = RarityWeights(*this, ClampedLevel);
	const int32 Count = ItemCount.Roll(Stream, GetDefault<ULootSettings>()->GetLevelMultiplier(ClampedLevel));

	TArray<FInventoryItemManifest> Rolled;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const int32 ItemIndex = WeightedRandom::PickIndex(Stream, Weights);
		if (ItemIndex == INDEX_NONE)
		{
			break;
		}
		const int32 Picked = WeightedRandom::PickIndex(Stream, RarityPicks);
		FLootGenerationParams Params;
		Params.Level = ClampedLevel;
		Params.Seed = static_cast<int32>(Stream.GetUnsignedInt());
		Params.Rarity = GetRarity(ForcedRarity != INDEX_NONE ? ForcedRarity : Picked);
		Rolled.Add(LootGenerator::Generate(*Items[ItemIndex].Item, Params));
	}
	return Rolled;
}
