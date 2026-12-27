// Chapters and story events for the tests (ChapterEnding).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyCharacter.h"
#include "GameplayTagContainer.h"
#include "Story/StoryChapter.h"
#include "Story/StoryComic.h"

namespace StoryTest
{
	inline FGameplayTag FirstEvent() { return FGameplayTag::RequestGameplayTag(TEXT("Story.Chapter1.Completed")); }
	inline FGameplayTag SecondEvent() { return FGameplayTag::RequestGameplayTag(TEXT("Story.Chapter2.Completed")); }

	inline UStoryChapter* MakeChapter(const FGameplayTag Event, const TSubclassOf<AEnemyCharacter> Boss = nullptr)
	{
		UStoryChapter* Chapter = NewObject<UStoryChapter>();
		Chapter->CompletedEvent = Event;
		Chapter->BossClass = Boss;
		return Chapter;
	}

	/** Pages with the texts "1", "2"... */
	inline UStoryComic* MakeComic(const FGameplayTag Event, const int32 Pages)
	{
		UStoryComic* Comic = NewObject<UStoryComic>();
		Comic->Event = Event;
		for (int32 Page = 1; Page <= Pages; ++Page)
		{
			Comic->Pages.AddDefaulted_GetRef().Text = FText::AsNumber(Page);
		}
		return Comic;
	}
}

#endif
