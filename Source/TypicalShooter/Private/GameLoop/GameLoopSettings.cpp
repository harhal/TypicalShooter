#include "GameLoop/GameLoopSettings.h"

FString UGameLoopSettings::GetLobbyURL() const
{
	return LobbyMap.IsNull() ? FString() : LobbyMap.GetLongPackageName();
}
