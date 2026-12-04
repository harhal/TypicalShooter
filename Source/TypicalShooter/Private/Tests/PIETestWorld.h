// PIE tests: the world to check. With Net Mode = Play As Listen Server there are several PIE worlds (server + clients);
// gameplay (spawning, loot, damage, enemies) runs with authority, so tests look at the first non-client world.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace PIETestWorld
{
	/** First PIE world with authority (standalone or listen server); null while PIE is not running. */
	inline UWorld* FindAuthority()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			UWorld* World = Context.World();
			if (Context.WorldType == EWorldType::PIE && World && World->GetNetMode() != NM_Client)
			{
				return World;
			}
		}
		return nullptr;
	}

	/** Destroys the pawns of every player but the first one (the other PIE clients of a listen server session), for
	 *  scenarios about a single player. */
	inline void RemoveOtherPlayerPawns(UWorld& World)
	{
		const APlayerController* First = World.GetFirstPlayerController();
		for (FConstPlayerControllerIterator It = World.GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* Controller = It->Get();
			APawn* Pawn = Controller && Controller != First ? Controller->GetPawn() : nullptr;
			if (Pawn)
			{
				Controller->UnPossess();
				Pawn->Destroy();
			}
		}
	}
}

#endif
