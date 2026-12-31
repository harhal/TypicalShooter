#include "ItemEditor/ItemBenchText.h"

#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemBuildText.h"
#include "ItemEditor/ItemBench.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "Items/ItemDefinition.h"

FText ItemBenchText::GetName(const UItemBench& Bench, const int32 Node)
{
	const FItemBenchItem& Item = Bench.GetItem(Node);
	const FInfo_ItemFragment* Info = Item.Manifest.GetFragmentOfType<FInfo_ItemFragment>();
	return Info && !Info->DisplayName.IsEmpty() ? Info->DisplayName : FText::FromString(GetNameSafe(Item.Definition));
}

TArray<FItemBenchLine> ItemBenchText::GetLines(const UItemBench& Bench, const int32 Node)
{
	const FItemBuildValues& Values = Bench.GetValues()[Node];
	TArray<FItemBenchLine> Lines;
	for (const FItemPropertyInfo& Info : GetDefault<UItemBuildSettings>()->Properties)
	{
		if (const float* Value = Values.Properties.Find(Info.Property))
		{
			Lines.Add({ Info.Name, Info.Format(*Value), 
				ItemBuildText::JoinParts(Info, Values.Parts.FindRef(Info.Property), [&Bench](const int32 Giver) { return GetName(Bench, Giver); }) });
		}
	}
	return Lines;
}

FText ItemBenchText::GetTraits(const UItemBench& Bench, const int32 Node)
{
	TArray<FText> Names;
	for (const FGameplayTag& Trait : Bench.GetValues()[Node].Traits)
	{
		Names.Add(FText::FromName(Trait.GetTagLeafName()));
	}
	return Names.IsEmpty() ? FText::GetEmpty() : FText::Format(UItemEditorSettings::GetText(EItemEditorText::Traits),
		FText::Join(GetDefault<UItemBuildSettings>()->PartTexts.Separator, Names));
}
