// The way back to the lobby for the tests: a test lobby and delay, the travel recorded instead of done.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "GameLoop/GameLoopSettings.h"
#include "GameLoop/RunSession.h"

namespace GameLoopReturnTest
{
	inline const TCHAR* TestLobby = TEXT("/Game/Test/Lvl_TestLobby.Lvl_TestLobby");

	/** Sets the lobby and the delay for one test, restores them after. */
	struct FSettingsScope
	{
		UGameLoopSettings* Settings = GetMutableDefault<UGameLoopSettings>();
		FSoftObjectPath OldLobby = Settings->LobbyMap;
		float OldDelay = Settings->RunEndDelay;

		FSettingsScope(const TCHAR* Lobby, const float Delay)
		{
			Settings->LobbyMap = FSoftObjectPath(Lobby);
			Settings->RunEndDelay = Delay;
		}

		~FSettingsScope()
		{
			Settings->LobbyMap = OldLobby;
			Settings->RunEndDelay = OldDelay;
		}
	};

	/** A run session whose travel is recorded instead of done. */
	inline TSharedRef<TArray<FString>> RecordTravel(URunSession& Session)
	{
		TSharedRef<TArray<FString>> Travels = MakeShared<TArray<FString>>();
		Session.SetTravelOverride([Travels](const FString& URL) { Travels->Add(URL); });
		return Travels;
	}
}

#endif
