#include "Loot/LootVarietyFragment.h"

#if WITH_EDITOR

#include "Content/ProblemText.h"
#include "InventoryItemManifest.h"
#include "ItemBuild/ItemBuildProblems.h"

namespace LootVarietyFragmentPrivate
{
	bool Changes(const FItemContribution& Given, const FGameplayTag& Property)
	{
		return Given.Changes.ContainsByPredicate([&Property](const FItemPropertyChange& Change) { return Change.Property == Property; });
	}

	bool HasNumber(const FItemBuild_ItemFragment& Build, const FGameplayTag& Property)
	{
		return Build.FindProperty(Property)
			|| Build.Contributions.ContainsByPredicate([&Property](const FItemUpgradeContribution& Given) { return Changes(Given, Property); })
			|| Build.Rules.ContainsByPredicate([&Property](const FItemBaseRule& Rule) { return Changes(Rule.Contribution, Property); });
	}
}

void FLootVariety_ItemFragment::FindProblems(const FInventoryItemManifest& Item, TArray<FString>& Out) const
{
	const FItemBuild_ItemFragment* Build = Item.GetFragmentOfType<FItemBuild_ItemFragment>();
	if (!Build)
	{
		Out.Add(PROBLEM_TEXT(TEXT("The loot varies an item that is neither a base nor an upgrade")));
		return;
	}
	for (const FLootPropertyVariety& Number : Numbers)
	{
		if (!LootVarietyFragmentPrivate::HasNumber(*Build, Number.Property))
		{
			Out.Add(PROBLEM_TEXT(TEXT("The loot varies the property \"%s\" the item has nothing to do with"), *Number.Property.ToString()));
		}
		if (FMath::Min(Number.Share.Min, Number.Share.Max) <= 0.f)
		{
			Out.Add(PROBLEM_TEXT(TEXT("The loot may lose the property \"%s\": its share must stay above 0"), *Number.Property.ToString()));
		}
	}
	for (int32 Index = 0; Index < PortLayouts.Num(); ++Index)
	{
		for (const FString& Problem : ItemBuildProblems::FindInPorts(*Build, PortLayouts[Index].Ports))
		{
			Out.Add(PROBLEM_TEXT(TEXT("Port layout %d: %s"), Index, *Problem));
		}
	}
	if (Modifiers.ContainsByPredicate([](const FLootModifierEntry& Entry) { return !Entry.Modifier; }))
	{
		Out.Add(PROBLEM_TEXT(TEXT("An entry of the modifiers is empty")));
	}
}

#endif
