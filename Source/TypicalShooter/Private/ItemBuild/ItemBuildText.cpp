#include "ItemBuild/ItemBuildText.h"

#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"

namespace ItemBuildTextPrivate
{
	/** First number the item gives, else its own; unset for a property it does not have. */
	TOptional<float> FindNumber(const FItemBuild_ItemFragment& Build, const FGameplayTag& Property)
	{
		for (const FItemUpgradeContribution& Given : Build.Contributions)
		{
			const FItemPropertyChange* Change = Given.Changes.FindByPredicate([&Property](const FItemPropertyChange& Each)
			{
				return Each.Property == Property && Each.Kind == EItemContributionKind::Add;
			});
			if (Change)
			{
				return Change->Value;
			}
		}
		const FItemOwnProperty* Own = Build.FindProperty(Property);
		return Own ? Own->Value : TOptional<float>();
	}
}

FText ItemBuildText::Describe(const FText& Format, const FItemBuild_ItemFragment& Build)
{
	FFormatNamedArguments Numbers;
	for (const FItemPropertyInfo& Info : GetDefault<UItemBuildSettings>()->Properties)
	{
		if (const TOptional<float> Number = ItemBuildTextPrivate::FindNumber(Build, Info.Property))
		{
			Numbers.Add(Info.Property.GetTagLeafName().ToString(), Info.Format(*Number));
		}
	}
	return FText::Format(Format, Numbers);
}
