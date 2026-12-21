// What the lobby allows (GameLoop R2): the lobby is the world of UGameLoopSettings::LobbyMap. There the player walks,
// jumps and sprints, but gets no starting items (so no attacks), never opens the inventory and meets no enemy waves;
// the hands are empty (no held weapon model) and the combat HUD (health, power sources, slots, crosshair) is hidden.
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
	/** Characters get their anim set's held weapon model. */
	TYPICALSHOOTER_API bool ShowsHeldWeapon(const UObject* WorldContext);
	/** The player's first person arms are drawn (the arms have no empty-handed pose yet, so the lobby hides them). */
	TYPICALSHOOTER_API bool ShowsFirstPersonArms(const UObject* WorldContext);
	/** The UPawnHudWidget counters and the crosshair are shown (when no screen covers the game). */
	TYPICALSHOOTER_API bool ShowsCombatHud(const UObject* WorldContext);
}
