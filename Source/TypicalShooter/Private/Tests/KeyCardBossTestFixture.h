// The run's key card on a boss as authored, for the tests of both.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyCharacter.h"
#include "Enemies/KeyCardMountComponent.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelKeyCard.h"

namespace KeyCardTest
{
	/** One wide cell of an arena around Middle on the floor, an enemy's spawn point Aside of it. */
	inline FKeyCardArena MakeArena(const FVector& Middle, const FVector& Aside)
	{
		FKeyCardArena Arena;
		Arena.Geometry.TileSize = 6000.f;
		Arena.Geometry.LayerHeight = 600.f;
		Arena.Geometry.Origin = Middle;
		Arena.Cells.Add(FLevelCell());
		Arena.SpawnPoints = {Middle + Aside};
		return Arena;
	}

	/** The project's card on Boss, as the level builder hangs it; null without a card class or a mount. */
	inline ALevelKeyCard* Hang(const AEnemyCharacter& Boss, const FKeyCardArena& Arena)
	{
		UKeyCardMountComponent* Mount = Boss.FindComponentByClass<UKeyCardMountComponent>();
		UClass* Class = ULevelGenSettings::Get().KeyCardClass.LoadSynchronous();
		if (!Mount || !Class)
		{
			return nullptr;
		}
		ALevelKeyCard* Card = Boss.GetWorld()->SpawnActorDeferred<ALevelKeyCard>(Class, Mount->GetComponentTransform());
		Card->HangOn(*Mount, Arena);
		Card->FinishSpawning(Mount->GetComponentTransform());
		return Card;
	}
}

#endif
