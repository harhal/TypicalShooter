#include "Loot/LootVarietyRoll.h"

#include "InventoryItemManifest.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "Random/WeightedRandom.h"
#include "Loot/LootVarietyFragment.h"

namespace LootVarietyRollPrivate
{
	/** The share of a number, with no more digits than the property is shown with: the item is what its text says. */
	float Scale(const float Value, const float Share, const FItemPropertyInfo* Info)
	{
		const float Scaled = Value * Share;
		return Info ? Info->Round(Scaled) : Scaled;
	}

	void ScaleChanges(TArray<FItemPropertyChange>& Changes, const FGameplayTag& Property, const float Share, const FItemPropertyInfo* Info)
	{
		for (FItemPropertyChange& Change : Changes)
		{
			if (Change.Property == Property)
			{
				// A share of the base (+25 %) is not written as the property is.
				Change.Value = Scale(Change.Value, Share, Change.Kind == EItemContributionKind::Add ? Info : nullptr);
			}
		}
	}

	void ScaleNumbers(FItemBuild_ItemFragment& Build, const FGameplayTag& Property, const float Share)
	{
		const FItemPropertyInfo* Info = GetDefault<UItemBuildSettings>()->FindProperty(Property);
		for (FItemOwnProperty& Own : Build.Properties)
		{
			if (Own.Property == Property)
			{
				Own.Value = Scale(Own.Value, Share, Info);
			}
		}
		for (FItemBaseRule& Rule : Build.Rules)
		{
			ScaleChanges(Rule.Contribution.Changes, Property, Share, Info);
		}
		for (FItemUpgradeContribution& Given : Build.Contributions)
		{
			ScaleChanges(Given.Changes, Property, Share, Info);
		}
	}

	void PickPorts(FItemBuild_ItemFragment& Build, const TArray<FLootPortLayout>& Layouts, FRandomStream& Stream)
	{
		TArray<float> Weights;
		for (const FLootPortLayout& Layout : Layouts)
		{
			Weights.Add(Layout.Weight);
		}
		if (const int32 Picked = WeightedRandom::PickIndex(Stream, Weights); Picked != INDEX_NONE)
		{
			Build.Ports = Layouts[Picked].Ports;
		}
	}
}

void LootVarietyRoll::ApplyNumbers(FItemBuild_ItemFragment& Build, TConstArrayView<FLootPropertyVariety> Numbers, FRandomStream& Stream, const float LevelMultiplier)
{
	for (const FLootPropertyVariety& Number : Numbers)
	{
		LootVarietyRollPrivate::ScaleNumbers(Build, Number.Property, Number.Share.Roll(Stream, LevelMultiplier));
	}
}

void LootVarietyRoll::Apply(FInventoryItemManifest& Manifest, FRandomStream& Stream, const float LevelMultiplier)
{
	using namespace LootVarietyRollPrivate;
	const FLootVariety_ItemFragment* Found = Manifest.GetFragmentOfType<FLootVariety_ItemFragment>();
	if (!Found)
	{
		return;
	}
	const FLootVariety_ItemFragment Variety = *Found;
	Manifest.Fragments.RemoveAll([](const TInstancedStruct<FItemFragment>& Fragment) { return Fragment.GetPtr<FLootVariety_ItemFragment>() != nullptr; });
	for (TInstancedStruct<FItemFragment>& Fragment : Manifest.Fragments)
	{
		if (FItemBuild_ItemFragment* Build = Fragment.GetMutablePtr<FItemBuild_ItemFragment>())
		{
			ApplyNumbers(*Build, Variety.Numbers, Stream, LevelMultiplier);
			PickPorts(*Build, Variety.PortLayouts, Stream);
		}
	}
}
