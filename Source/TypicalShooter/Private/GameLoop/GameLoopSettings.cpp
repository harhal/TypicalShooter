#include "GameLoop/GameLoopSettings.h"

FString UGameLoopSettings::GetLobbyURL() const
{
	return LobbyMap.IsNull() ? FString() : LobbyMap.GetLongPackageName();
}

FString UGameLoopSettings::GetRunMapURL() const
{
	return RunMap.IsNull() ? FString() : RunMap.GetLongPackageName();
}
