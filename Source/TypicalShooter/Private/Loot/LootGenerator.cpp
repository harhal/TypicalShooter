#include "Loot/LootGenerator.h"

#include "Difficulty/DifficultyLevelSettings.h"
#include "Items/ItemDefinition.h"
#include "Loot/LootItemModifiers.h"
#include "Loot/LootModifier.h"
#include "Loot/LootModifierPicker.h"
#include "Loot/LootOriginFragment.h"
#include "Loot/LootSettings.h"
#include "Loot/LootVarietyFragment.h"
#include "Loot/LootVarietyRoll.h"

namespace LootGeneratorPrivate
{
	template<typename T>
	void AddFragment(FInventoryItemManifest& Manifest, const T& Fragment)
	{
		Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<T>(Fragment));
	}

	FLootOrigin_ItemFragment MakeOrigin(const UItemDefinition& Item, const FLootGenerationParams& Params, TConstArrayView<const ULootModifier*> Modifiers)
	{
		FLootOrigin_ItemFragment Origin;
		Origin.Item = &Item;
		Origin.Level = DifficultyLevel::Clamp(Params.Level);
		Origin.Seed = Params.Seed;
		// Copies of an item without a variety are all the same: a rarity would promise something.
		Origin.Rarity = Item.Manifest.GetFragmentOfType<FLootVariety_ItemFragment>() ? Params.Rarity : nullptr;
		Origin.Modifiers = Modifiers;
		return Origin;
	}
}

FInventoryItemManifest LootGenerator::Generate(const UItemDefinition& Item, const FLootGenerationParams& Params)
{
	using namespace LootGeneratorPrivate;
	FRandomStream Stream(Params.Seed);
	FInventoryItemManifest Manifest = Item.Manifest;
	const float LevelMultiplier = GetDefault<ULootSettings>()->GetLevelMultiplier(DifficultyLevel::Clamp(Params.Level));
	LootVarietyRoll::Apply(Manifest, Stream, LevelMultiplier);
	TArray<const ULootModifier*> Modifiers;
	if (const FLootVariety_ItemFragment* Variety = Item.Manifest.GetFragmentOfType<FLootVariety_ItemFragment>())
	{
		Modifiers = LootModifierPicker::Pick(Variety->Modifiers, Params.Rarity, Stream);
		LootItemModifiers::Apply(Manifest, Modifiers, Stream, LevelMultiplier);
	}
	AddFragment(Manifest, MakeOrigin(Item, Params, Modifiers));
	return Manifest;
}
