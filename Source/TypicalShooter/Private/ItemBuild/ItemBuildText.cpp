#include "ItemBuild/ItemBuildText.h"

#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"

namespace ItemBuildTextPrivate
{
	const FItemPropertyChange* FindChange(const FItemContribution& Given, const FGameplayTag& Property, const EItemContributionKind Kind)
	{
		return Given.Changes.FindByPredicate([&Property, Kind](const FItemPropertyChange& Each) { return Each.Property == Property && Each.Kind == Kind; });
	}

	/** The first change of the property by what the item gives, then by its own rules. */
	const FItemPropertyChange* FindChange(const FItemBuild_ItemFragment& Build, const FGameplayTag& Property, const EItemContributionKind Kind, const bool bRules)
	{
		const FItemPropertyChange* Found = nullptr;
		for (int32 Index = 0; Index < Build.Contributions.Num() && !Found; ++Index)
		{
			Found = FindChange(Build.Contributions[Index], Property, Kind);
		}
		for (int32 Index = 0; Index < Build.Rules.Num() && bRules && !Found; ++Index)
		{
			Found = FindChange(Build.Rules[Index].Contribution, Property, Kind);
		}
		return Found;
	}

	/** Unset for a property the item has nothing to do with. */
	TOptional<FText> Write(const FItemBuild_ItemFragment& Build, const FItemPropertyInfo& Info)
	{
		if (const FItemPropertyChange* Given = FindChange(Build, Info.Property, EItemContributionKind::Add, false))
		{
			return Info.Format(Given->Value);
		}
		if (const FItemOwnProperty* Own = Build.FindProperty(Info.Property))
		{
			return Info.Format(Own->Value);
		}
		if (const FItemPropertyChange* Added = FindChange(Build, Info.Property, EItemContributionKind::Add, true))
		{
			return Info.Format(Added->Value);
		}
		const FItemPropertyChange* Share = FindChange(Build, Info.Property, EItemContributionKind::Share, true);
		return Share ? FText::AsPercent(Share->Value) : TOptional<FText>();
	}
}

FText ItemBuildText::Describe(const FText& Format, const FItemBuild_ItemFragment& Build)
{
	FFormatNamedArguments Numbers;
	for (const FItemPropertyInfo& Info : GetDefault<UItemBuildSettings>()->Properties)
	{
		if (const TOptional<FText> Number = ItemBuildTextPrivate::Write(Build, Info))
		{
			Numbers.Add(Info.Property.GetTagLeafName().ToString(), *Number);
		}
	}
	return FText::Format(Format, Numbers);
}
