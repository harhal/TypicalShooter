// What the lobby allows (GameLoop R2): the lobby is the world of UGameLoopSettings::LobbyMap. There the player walks,
// jumps and sprints, but gets no starting items (so no attacks), never opens the inventory and meets no enemy waves.
// Every machine decides alike: the map is the same on the server and the clients.

#pragma once

#include "CoreMinimal.h"

namespace GameLoopRules
{
	/** WorldContext's world is the lobby map (PIE prefixes ignored). */
	TYPICALSHOOTER_API bool IsLobby(const UObject* WorldContext);

	TYPICALSHOOTER_API bool ShouldGrantStartingItems(const UObject* WorldContext);
	TYPICALSHOOTER_API bool CanOpenInventory(const UObject* WorldContext);
	TYPICALSHOOTER_API bool AllowsEnemyWaves(const UObject* WorldContext);
}
