// Finding the comic of a story event and paging through it (ChapterEnding R9, R14). Pure: no widgets, no input.

#pragma once

#include "CoreMinimal.h"

class UStoryComic;
struct FGameplayTag;

namespace StoryComics
{
	/** The comic of Event among UStorySettings::Comics; nullptr if it has none (or one without pages). */
	TYPICALSHOOTER_API const UStoryComic* FindForEvent(FGameplayTag Event);
	TYPICALSHOOTER_API const UStoryComic* FindForEvent(TConstArrayView<const UStoryComic*> Comics, FGameplayTag Event);

	/** Human-readable problems of the list; empty = usable. */
	TYPICALSHOOTER_API TArray<FString> Validate(TConstArrayView<const UStoryComic*> Comics);
}

/** Where a reader is in a comic. */
struct TYPICALSHOOTER_API FComicReading
{
	int32 PageCount = 0;
	int32 Page = 0;
	bool bFinished = false;

	/** One page on (1) or back (-1), never past the first / last one. */
	void Step(int32 Direction);
	/** The next page; on the last one the comic is finished. */
	void Confirm();
	/** Finished at once, on the last page. */
	void Skip();
};
