#include "ServerClock.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

double ServerClock::Now(const UWorld* World)
{
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState ? GameState->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}
