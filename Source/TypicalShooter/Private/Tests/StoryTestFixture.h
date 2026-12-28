// Chapters and story events for the tests (ChapterEnding).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyCharacter.h"
#include "Engine/GameInstance.h"
#include "GameplayTagContainer.h"
#include "Kismet/GameplayStatics.h"
#include "Meta/MetaProgressSettings.h"
#include "Meta/MetaProgressSubsystem.h"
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

	/** The tests' own save: the player's real progress is never touched. */
	inline const TCHAR* SaveSlot = TEXT("Story_AutomationTest");

	/** The progress saved in SaveSlot. */
	inline UMetaProgressSubsystem* LoadProgress()
	{
		UMetaProgressSubsystem* Progress = NewObject<UMetaProgressSubsystem>(NewObject<UGameInstance>());
		Progress->Load(SaveSlot);
		return Progress;
	}

	/** Game instances started from now on (PIE) use SaveSlot, with only Events in it, until RestoreSave. */
	inline void UseSave(const TArray<FGameplayTag>& Events)
	{
		UGameplayStatics::DeleteGameInSlot(SaveSlot, 0);
		UMetaProgressSubsystem* Progress = LoadProgress();
		for (const FGameplayTag& Event : Events)
		{
			Progress->AddStoryEvent(Event);
		}
		GetMutableDefault<UMetaProgressSettings>()->SlotName = SaveSlot;
	}

	inline void RestoreSave()
	{
		UGameplayStatics::DeleteGameInSlot(SaveSlot, 0);
		GetMutableDefault<UMetaProgressSettings>()->ReloadConfig();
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
