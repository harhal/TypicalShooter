// Tests of the run without the game loop's lobby (a won run starts a new one in place, Run R10): clears
// UGameLoopSettings::LobbyMap for the scope and restores it.

#pragma once

#include "CoreMinimal.h"
#include "GameLoop/GameLoopSettings.h"

namespace GameLoopTest
{
	struct FNoLobbyScope
	{
		UGameLoopSettings* Settings = GetMutableDefault<UGameLoopSettings>();
		FSoftObjectPath OldLobby = Settings->LobbyMap;

		FNoLobbyScope() { Settings->LobbyMap.Reset(); }
		~FNoLobbyScope() { Settings->LobbyMap = OldLobby; }
	};
}
