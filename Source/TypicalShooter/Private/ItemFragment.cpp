#include "ItemFragment.h"

#if WITH_EDITOR

#include "Content/ProblemText.h"

void FInfo_ItemFragment::FindProblems(const FInventoryItemManifest& Item, TArray<FString>& Out) const
{
	if (DisplayName.IsEmpty())
	{
		Out.Add(PROBLEM_TEXT(TEXT("The item has no name")));
	}
	if (Description.IsEmpty())
	{
		Out.Add(PROBLEM_TEXT(TEXT("The item has no description")));
	}
	if (!Icon)
	{
		Out.Add(PROBLEM_TEXT(TEXT("The item has no icon")));
	}
}

#endif
