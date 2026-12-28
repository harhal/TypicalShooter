// How the story begins (ChapterEnding R15, R16): on a player's first visit to the lobby his own machine shows the comic of
// UStorySettings::LobbyEvent; the event is saved once the comic is read or skipped. Nobody else waits for it.

#pragma once

#include "CoreMinimal.h"

class UComicScreenComponent;
class UMetaProgressSubsystem;

namespace StoryIntro
{
	/** In the lobby: Play with the player's own progress. */
	void PlayInLobby(UComicScreenComponent& Screen);

	/** Shows the comic unless the event is in Progress already. */
	TYPICALSHOOTER_API void Play(UComicScreenComponent& Screen, UMetaProgressSubsystem& Progress);
}
