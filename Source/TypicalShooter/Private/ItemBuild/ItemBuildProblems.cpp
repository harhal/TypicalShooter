#include "ItemBuild/ItemBuildProblems.h"

#if WITH_EDITOR

#include "Abilities/GameplayAbility.h"
#include "Content/ProblemText.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemBuildTags.h"

namespace ItemBuildProblemsPrivate
{
	bool IsDescribed(const FGameplayTag& Property)
	{
		return GetDefault<UItemBuildSettings>()->FindProperty(Property) != nullptr;
	}

	void CheckRoles(const FItemBuild_ItemFragment& Build, const FGameplayTagContainer& SlotRoles, TArray<FString>& Out)
	{
		if (Build.Roles.IsEmpty())
		{
			Out.Add(PROBLEM_TEXT(TEXT("The item has no role: it fits no slot and no port")));
			return;
		}
		const bool bBase = Build.Roles.HasAnyExact(SlotRoles);
		if (bBase && !Build.Ability)
		{
			Out.Add(PROBLEM_TEXT(TEXT("The item has the role of a slot, but no ability: it does nothing there")));
		}
		if (!bBase && Build.Ability)
		{
			Out.Add(PROBLEM_TEXT(TEXT("The item has an ability, but not the role of any slot: the ability never works")));
		}
		for (const FGameplayTag& Role : Build.Roles)
		{
			const bool bGives = Build.Contributions.ContainsByPredicate([&Role](const FItemUpgradeContribution& Given) { return Given.Roles.HasTagExact(Role); });
			if (!SlotRoles.HasTagExact(Role) && !bGives)
			{
				Out.Add(PROBLEM_TEXT(TEXT("The item gives nothing in the role %s"), *Role.ToString()));
			}
		}
	}

	void CheckProperties(const FItemBuild_ItemFragment& Build, TArray<FString>& Out)
	{
		TSet<FGameplayTag> Seen;
		for (const FItemOwnProperty& Own : Build.Properties)
		{
			bool bTwice = false;
			Seen.Add(Own.Property, &bTwice);
			if (!IsDescribed(Own.Property))
			{
				Out.Add(PROBLEM_TEXT(TEXT("Own property \"%s\" is not described in Project Settings -> Item Build"), *Own.Property.ToString()));
			}
			else if (bTwice)
			{
				Out.Add(PROBLEM_TEXT(TEXT("The item has the property %s twice"), *Own.Property.ToString()));
			}
		}
		if (Build.FindProperty(ItemBuildTags::Item_Property_RequiredPower) && !Build.FindProperty(ItemBuildTags::Item_Property_Power))
		{
			Out.Add(PROBLEM_TEXT(TEXT("The item requires power, but has no property for it")));
		}
	}

	/** Where = which contribution or rule it is. */
	void CheckGiven(const FItemBuild_ItemFragment& Build, const FItemContribution& Given, const FString& Where, TArray<FString>& Out)
	{
		for (const FItemCondition& Condition : Given.Conditions)
		{
			if (!Build.FindProperty(Condition.Property))
			{
				Out.Add(PROBLEM_TEXT(TEXT("%s: a condition on the property \"%s\" the item does not have"), *Where, *Condition.Property.ToString()));
			}
		}
		for (const FItemPropertyChange& Change : Given.Changes)
		{
			if (!IsDescribed(Change.Property))
			{
				Out.Add(PROBLEM_TEXT(TEXT("%s: the property \"%s\" is not described in Project Settings -> Item Build"), *Where, *Change.Property.ToString()));
			}
		}
		if (Given.Traits.Added.HasAnyExact(Given.Traits.Removed))
		{
			Out.Add(PROBLEM_TEXT(TEXT("%s: adds and removes the same trait"), *Where));
		}
		if (Given.Changes.IsEmpty() && Given.Traits.Added.IsEmpty() && Given.Traits.Removed.IsEmpty() && Given.Replacements.IsEmpty())
		{
			Out.Add(PROBLEM_TEXT(TEXT("%s: gives nothing"), *Where));
		}
	}

	void CheckContributions(const FItemBuild_ItemFragment& Build, TArray<FString>& Out)
	{
		for (int32 Index = 0; Index < Build.Contributions.Num(); ++Index)
		{
			const FItemUpgradeContribution& Given = Build.Contributions[Index];
			const FString Where = PROBLEM_TEXT(TEXT("Contribution %d"), Index);
			if (Given.Roles.IsEmpty())
			{
				Out.Add(PROBLEM_TEXT(TEXT("%s: has no role, it is given nowhere"), *Where));
			}
			else if (!Build.Roles.HasAllExact(Given.Roles))
			{
				Out.Add(PROBLEM_TEXT(TEXT("%s: has a role the item does not have"), *Where));
			}
			CheckGiven(Build, Given, Where, Out);
		}
	}

	void CheckRules(const FItemBuild_ItemFragment& Build, TArray<FString>& Out)
	{
		for (int32 Index = 0; Index < Build.Rules.Num(); ++Index)
		{
			const FItemBaseRule& Rule = Build.Rules[Index];
			const FString Where = PROBLEM_TEXT(TEXT("Rule %d"), Index);
			CheckGiven(Build, Rule.Contribution, Where, Out);
			for (const FItemPropertyChange& Change : Rule.Contribution.Changes)
			{
				if (IsDescribed(Change.Property) && !Build.FindProperty(Change.Property))
				{
					Out.Add(PROBLEM_TEXT(TEXT("%s: changes the property %s the item does not have"), *Where, *Change.Property.ToString()));
				}
			}
			if (Rule.PerProperty.IsValid() && !Build.FindProperty(Rule.PerProperty))
			{
				Out.Add(PROBLEM_TEXT(TEXT("%s: counts the property %s the item does not have"), *Where, *Rule.PerProperty.ToString()));
			}
			if (Rule.PerProperty.IsValid() && Rule.Step <= 0.f)
			{
				Out.Add(PROBLEM_TEXT(TEXT("%s: the step must be above 0"), *Where));
			}
		}
	}
}

TArray<FString> ItemBuildProblems::Find(const FItemBuild_ItemFragment& Build, const FGameplayTagContainer& SlotRoles)
{
	using namespace ItemBuildProblemsPrivate;
	TArray<FString> Problems;
	CheckRoles(Build, SlotRoles, Problems);
	CheckProperties(Build, Problems);
	CheckContributions(Build, Problems);
	CheckRules(Build, Problems);
	Problems.Append(FindInPorts(Build, Build.Ports));
	return Problems;
}

TArray<FString> ItemBuildProblems::FindInPorts(const FItemBuild_ItemFragment& Build, TConstArrayView<FItemPort> Ports)
{
	TArray<FString> Problems;
	TSet<EHexFace> Faces;
	for (const FItemPort& Port : Ports)
	{
		const FString Where = PROBLEM_TEXT(TEXT("Port %s"), *UEnum::GetDisplayValueAsText(Port.Face).ToString());
		bool bTaken = false;
		Faces.Add(Port.Face, &bTaken);
		if (bTaken)
		{
			Problems.Add(PROBLEM_TEXT(TEXT("%s: the face has two ports"), *Where));
		}
		if (Port.Role.IsValid() == Port.Resource.IsValid())
		{
			Problems.Add(PROBLEM_TEXT(TEXT("%s: needs either a role or a resource"), *Where));
		}
		for (const FGameplayTag& Given : Port.Gives)
		{
			if (!Build.FindProperty(Given))
			{
				Problems.Add(PROBLEM_TEXT(TEXT("%s: gives the property %s the item does not have"), *Where, *Given.ToString()));
			}
		}
	}
	return Problems;
}

#endif
