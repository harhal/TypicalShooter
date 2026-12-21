#include "GameLoop/GameLoopRules.h"

#include "Engine/World.h"
#include "GameLoop/GameLoopSettings.h"

bool GameLoopRules::IsLobby(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const FString Lobby = GetDefault<UGameLoopSettings>()->GetLobbyURL();
	if (!World || Lobby.IsEmpty())
	{
		return false;
	}
	return UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()) == Lobby;
}

bool GameLoopRules::ShouldGrantStartingItems(const UObject* WorldContext)
{
	return !IsLobby(WorldContext);
}

bool GameLoopRules::CanOpenInventory(const UObject* WorldContext)
{
	return !IsLobby(WorldContext);
}

bool GameLoopRules::AllowsEnemyWaves(const UObject* WorldContext)
{
	return !IsLobby(WorldContext);
}
