// Chapters and story events for the tests (ChapterEnding).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyCharacter.h"
#include "GameplayTagContainer.h"
#include "Story/StoryChapter.h"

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
}

#endif
