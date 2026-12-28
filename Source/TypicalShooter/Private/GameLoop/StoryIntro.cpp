#include "GameLoop/StoryIntro.h"

#include "GameLoop/ComicScreenComponent.h"
#include "GameLoop/GameLoopRules.h"
#include "Meta/MetaProgressSubsystem.h"
#include "Story/StoryComic.h"
#include "Story/StoryComics.h"
#include "Story/StorySettings.h"

void StoryIntro::PlayInLobby(UComicScreenComponent& Screen)
{
	UMetaProgressSubsystem* Progress = UMetaProgressSubsystem::Get(&Screen);
	if (Progress && GameLoopRules::IsLobby(&Screen))
	{
		Play(Screen, *Progress);
	}
}

void StoryIntro::Play(UComicScreenComponent& Screen, UMetaProgressSubsystem& Progress)
{
	const FGameplayTag Event = GetDefault<UStorySettings>()->LobbyEvent;
	const UStoryComic* Comic = Progress.GetStoryEvents().HasTagExact(Event) ? nullptr : StoryComics::FindForEvent(Event);
	if (!Comic)
	{
		return;
	}
	Screen.Play(*Comic, FSimpleDelegate::CreateWeakLambda(&Progress, [&Progress, Event, WeakScreen = MakeWeakObjectPtr(&Screen)]()
	{
		Progress.AddStoryEvent(Event);
		if (UComicScreenComponent* Shown = WeakScreen.Get())
		{
			Shown->Close();
		}
	}));
}
