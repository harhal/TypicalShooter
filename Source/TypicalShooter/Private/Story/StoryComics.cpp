#include "Story/StoryComics.h"

#include "Content/ProblemText.h"
#include "Story/StoryComic.h"
#include "Story/StorySettings.h"

const UStoryComic* StoryComics::FindForEvent(const FGameplayTag Event)
{
	TArray<const UStoryComic*> Comics;
	for (const TSoftObjectPtr<UStoryComic>& Comic : GetDefault<UStorySettings>()->Comics)
	{
		Comics.Add(Comic.LoadSynchronous());
	}
	return FindForEvent(Comics, Event);
}

const UStoryComic* StoryComics::FindForEvent(const TConstArrayView<const UStoryComic*> Comics, const FGameplayTag Event)
{
	const UStoryComic* const* Found = Comics.FindByPredicate([Event](const UStoryComic* Comic)
	{
		return Comic && Event.IsValid() && Comic->Event == Event && Comic->Pages.Num() > 0;
	});
	return Found ? *Found : nullptr;
}

TArray<FString> StoryComics::Validate(const TConstArrayView<const UStoryComic*> Comics)
{
	TArray<FString> Problems;
	FGameplayTagContainer Known;
	for (int32 Index = 0; Index < Comics.Num(); ++Index)
	{
		const UStoryComic* Comic = Comics[Index];
		if (!Comic)
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Comic %d is not set"), Index + 1));
		}
		else if (Comic->Pages.IsEmpty())
		{
			Problems.Add(PROBLEM_TEXT(TEXT("%s has no pages"), *Comic->GetName()));
		}
		else if (!Comic->Event.IsValid())
		{
			Problems.Add(PROBLEM_TEXT(TEXT("%s has no story event: nothing shows it"), *Comic->GetName()));
		}
		else if (Known.HasTagExact(Comic->Event))
		{
			Problems.Add(PROBLEM_TEXT(TEXT("%s: an earlier comic has its story event"), *Comic->GetName()));
		}
		else
		{
			Known.AddTag(Comic->Event);
		}
	}
	return Problems;
}

void FComicReading::Step(const int32 Direction)
{
	Page = FMath::Clamp(Page + Direction, 0, FMath::Max(0, PageCount - 1));
}

void FComicReading::Confirm()
{
	bFinished |= Page >= PageCount - 1;
	Step(1);
}

void FComicReading::Skip()
{
	Step(PageCount);
	bFinished = true;
}
