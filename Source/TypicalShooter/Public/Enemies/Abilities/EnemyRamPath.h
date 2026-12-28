// What a ramming enemy runs into along a straight way (BossCentaur R9, R10, R12): players, cover it smashes, and walls and pillars
// that stop it. Low steps and loose things do not count.

#pragma once

#include "CoreMinimal.h"

class AEnemyCharacter;

struct TYPICALSHOOTER_API FEnemyRamPath
{
	/** Cover that breaks under it, however far along the way. */
	TArray<AActor*> Smashed;

	/** The nearest player before any wall; null: none. */
	APawn* Player = nullptr;

	/** A wall or a pillar is in the way, before any player. */
	bool bWall = false;

	/** The way of Enemy's body, Width across, from where it stands over Distance along the flat Direction. */
	static FEnemyRamPath Look(const AEnemyCharacter& Enemy, const FVector& Direction, float Distance, float Width);
};
