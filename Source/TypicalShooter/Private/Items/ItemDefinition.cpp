#include "Items/ItemDefinition.h"

#if WITH_EDITOR

#include "Content/ProblemText.h"
#include "Misc/DataValidation.h"

TArray<FString> UItemDefinition::FindProblems() const
{
	TArray<FString> Problems;
	for (int32 Index = 0; Index < Manifest.Fragments.Num(); ++Index)
	{
		if (const FItemFragment* Fragment = Manifest.Fragments[Index].GetPtr<FItemFragment>())
		{
			Fragment->FindProblems(Manifest, Problems);
		}
		else
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Fragment %d is empty"), Index));
		}
	}
	return Problems;
}

EDataValidationResult UItemDefinition::IsDataValid(FDataValidationContext& Context) const
{
	const TArray<FString> Problems = FindProblems();
	for (const FString& Problem : Problems)
	{
		Context.AddError(FText::FromString(Problem));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Problems.IsEmpty() ? EDataValidationResult::Valid : EDataValidationResult::Invalid);
}

#endif
