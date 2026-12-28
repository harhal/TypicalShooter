#include "Story/StoryChapters.h"

#include "Content/ProblemText.h"
#include "Story/StoryChapter.h"

const UStoryChapter* StoryChapters::PickCurrent(const TConstArrayView<TObjectPtr<const UStoryChapter>> Chapters, const FGameplayTagContainer& Events)
{
	for (const UStoryChapter* Chapter : Chapters)
	{
		if (Chapter && !Events.HasTagExact(Chapter->CompletedEvent))
		{
			return Chapter;
		}
	}
	return Chapters.IsEmpty() ? nullptr : Chapters.Last().Get();
}

TArray<FString> StoryChapters::Validate(const TConstArrayView<TObjectPtr<const UStoryChapter>> Chapters)
{
	TArray<FString> Problems;
	FGameplayTagContainer Known;
	for (int32 Index = 0; Index < Chapters.Num(); ++Index)
	{
		const UStoryChapter* Chapter = Chapters[Index];
		if (!Chapter)
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Chapter %d is not set"), Index + 1));
		}
		else if (!Chapter->CompletedEvent.IsValid())
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Chapter %d has no completed event: it would never end"), Index + 1));
		}
		else if (Known.HasTagExact(Chapter->CompletedEvent))
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Chapter %d has the completed event of an earlier chapter"), Index + 1));
		}
		else
		{
			Known.AddTag(Chapter->CompletedEvent);
		}
	}
	return Problems;
}
