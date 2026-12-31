#include "ItemEditor/ItemBenchText.h"

#include "ItemBuild/ItemBuildSettings.h"
#include "ItemEditor/ItemBench.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "Items/ItemDefinition.h"

namespace ItemBenchTextPrivate
{
	FText GetSource(const UItemBench& Bench, const FItemValuePart& Part)
	{
		switch (Part.Source)
		{
		case EItemValueSource::Own: return UItemEditorSettings::GetText(EItemEditorText::PartOwn);
		case EItemValueSource::Slot: return UItemEditorSettings::GetText(EItemEditorText::PartSlot);
		case EItemValueSource::Rule: return UItemEditorSettings::GetText(EItemEditorText::PartRule);
		case EItemValueSource::Limit: return UItemEditorSettings::GetText(EItemEditorText::PartLimit);
		default: return ItemBenchText::GetName(Bench, Part.Node);
		}
	}

	FText GetNumber(const FItemPropertyInfo& Info, const FItemValuePart& Part)
	{
		FNumberFormattingOptions Options;
		Options.AlwaysSign = true;
		Options.MaximumFractionalDigits = Info.FractionDigits;
		return Part.Kind == EItemContributionKind::Share ? FText::AsPercent(Part.Value, &Options) : FText::AsNumber(Part.Value, &Options);
	}

	FText JoinParts(const UItemBench& Bench, const FItemPropertyInfo& Info, const TArray<FItemValuePart>& Parts)
	{
		if (Parts.IsEmpty() || (Parts.Num() == 1 && Parts[0].Source == EItemValueSource::Own))
		{
			return FText::GetEmpty();
		}
		TArray<FText> Written;
		for (const FItemValuePart& Part : Parts)
		{
			Written.Add(FText::Format(UItemEditorSettings::GetText(EItemEditorText::Part), GetSource(Bench, Part), GetNumber(Info, Part)));
		}
		return FText::Join(UItemEditorSettings::GetText(EItemEditorText::PartSeparator), Written);
	}
}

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
			Lines.Add({ Info.Name, Info.Format(*Value), ItemBenchTextPrivate::JoinParts(Bench, Info, Values.Parts.FindRef(Info.Property)) });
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
		FText::Join(UItemEditorSettings::GetText(EItemEditorText::PartSeparator), Names));
}
