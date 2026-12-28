// Pure helpers over the story's chapters, in their order (ChapterEnding R5).

#pragma once

#include "CoreMinimal.h"

class UStoryChapter;
struct FGameplayTagContainer;

namespace StoryChapters
{
	/** The first chapter whose ending has not happened; the last one when all have; nullptr without chapters. */
	TYPICALSHOOTER_API const UStoryChapter* PickCurrent(TConstArrayView<TObjectPtr<const UStoryChapter>> Chapters, const FGameplayTagContainer& Events);

	/** Human-readable problems of the list; empty = usable. */
	TYPICALSHOOTER_API TArray<FString> Validate(TConstArrayView<TObjectPtr<const UStoryChapter>> Chapters);
}
