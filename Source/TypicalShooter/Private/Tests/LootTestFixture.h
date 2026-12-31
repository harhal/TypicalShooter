// Shared helpers for TypicalShooter.Loot.* tests.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryItemManifest.h"
#include "Items/ItemDefinition.h"
#include "Loot/LootModifier.h"
#include "Loot/LootRarity.h"
#include "Loot/LootOriginFragment.h"
#include "Loot/LootVarietyFragment.h"

namespace LootTestFixture
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** An item asset with an empty pool of modifiers. */
	inline UItemDefinition* MakeItem()
	{
		UItemDefinition* Item = NewObject<UItemDefinition>();
		Item->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FLootVariety_ItemFragment>(FLootVariety_ItemFragment()));
		return Item;
	}

	inline TArray<FLootModifierEntry>& PoolOf(UItemDefinition& Item)
	{
		return Item.Manifest.Fragments[0].GetMutable<FLootVariety_ItemFragment>().Modifiers;
	}

	inline ULootModifier* MakeModifier(const int32 Tier, const FGameplayTag& Tag)
	{
		ULootModifier* Modifier = NewObject<ULootModifier>();
		Modifier->Tier = Tier;
		Modifier->Tag = Tag;
		return Modifier;
	}

	inline ULootRarity* MakeRarity(std::initializer_list<TPair<int32, FGameplayTag>> Slots)
	{
		ULootRarity* Rarity = NewObject<ULootRarity>();
		for (const TPair<int32, FGameplayTag>& Slot : Slots)
		{
			FLootModifierSlot& Added = Rarity->Slots.AddDefaulted_GetRef();
			Added.Tier = Slot.Key;
			Added.Tag = Slot.Value;
		}
		return Rarity;
	}

	inline void AddToPool(UItemDefinition& Item, const ULootModifier* Modifier, const float Weight = 1.f)
	{
		FLootModifierEntry& Entry = PoolOf(Item).AddDefaulted_GetRef();
		Entry.Modifier = Modifier;
		Entry.Weight = Weight;
	}

	inline const FLootOrigin_ItemFragment* OriginOf(const FInventoryItemManifest& Manifest)
	{
		return Manifest.GetFragmentOfType<FLootOrigin_ItemFragment>();
	}
	const FLootOrigin_ItemFragment* OriginOf(FInventoryItemManifest&&) = delete;
}

#endif
