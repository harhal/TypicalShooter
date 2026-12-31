#include "Loot/LootItemModifiers.h"

#include "InventoryItemManifest.h"
#include "ItemBuild/ItemBuildText.h"
#include "Loot/LootModifier.h"
#include "Loot/LootSettings.h"
#include "Loot/LootVarietyRoll.h"

namespace LootItemModifiersPrivate
{
	/** What the modifier adds to this very item, its numbers rolled. */
	FItemBuild_ItemFragment Roll(const FLootItemAddition& Addition, FRandomStream& Stream, const float LevelMultiplier)
	{
		FItemBuild_ItemFragment Added;
		Added.Properties = Addition.Properties;
		Added.Traits = Addition.Traits;
		Added.Rules = Addition.Rules;
		Added.Contributions = Addition.Contributions;
		LootVarietyRoll::ApplyNumbers(Added, Addition.Numbers, Stream, LevelMultiplier);
		return Added;
	}

	void Add(FItemBuild_ItemFragment& Build, const FItemBuild_ItemFragment& Added)
	{
		for (const FItemOwnProperty& Property : Added.Properties)
		{
			FItemOwnProperty* Own = Build.Properties.FindByPredicate([&Property](const FItemOwnProperty& Each) { return Each.Property == Property.Property; });
			if (Own)
			{
				Own->Value += Property.Value;
			}
			else
			{
				Build.Properties.Add(Property);
			}
		}
		Build.Traits.AppendTags(Added.Traits);
		Build.Rules.Append(Added.Rules);
		Build.Contributions.Append(Added.Contributions);
	}

	void AddLines(FInventoryItemManifest& Manifest, const TArray<FText>& Lines)
	{
		for (TInstancedStruct<FItemFragment>& Fragment : Manifest.Fragments)
		{
			if (FInfo_ItemFragment* Info = Fragment.GetMutablePtr<FInfo_ItemFragment>())
			{
				TArray<FText> All = { Info->Description };
				All.Append(Lines);
				Info->Description = FText::Join(GetDefault<ULootSettings>()->LineSeparator, All);
			}
		}
	}
}

void LootItemModifiers::Apply(FInventoryItemManifest& Manifest, TConstArrayView<const ULootModifier*> Modifiers, FRandomStream& Stream, const float LevelMultiplier)
{
	using namespace LootItemModifiersPrivate;
	TInstancedStruct<FItemFragment>* Found = Manifest.Fragments.FindByPredicate(
		[](const TInstancedStruct<FItemFragment>& Fragment) { return Fragment.GetPtr<FItemBuild_ItemFragment>() != nullptr; });
	if (!Found || Modifiers.IsEmpty())
	{
		return;
	}
	FItemBuild_ItemFragment& Build = Found->GetMutable<FItemBuild_ItemFragment>();
	TArray<FText> Lines;
	for (const ULootModifier* Modifier : Modifiers)
	{
		const FItemBuild_ItemFragment Added = Roll(Modifier->Addition, Stream, LevelMultiplier);
		Add(Build, Added);
		Lines.Add(ItemBuildText::Describe(Modifier->DescriptionLine, Added));
	}
	AddLines(Manifest, Lines);
}
