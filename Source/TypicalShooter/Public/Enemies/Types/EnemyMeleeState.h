// Phases of the melee attack of AEnemyLunger (enemy tactics R14); replicated, so every machine animates them.

#pragma once

#include "CoreMinimal.h"
#include "EnemyMeleeState.generated.h"

UENUM(BlueprintType)
enum class EEnemyMeleeState : uint8
{
	Idle,
	WindUp,
	Lunge,
	Recover,
	/** Summoned: rises from the floor, does not move or attack yet. */
	Arrive,
	/** The scavenger grinds what lies on the floor. */
	Shred,
	/** The scavenger has caught a human, holds and grinds them, lets go. */
	Grip,
	Grind,
	LetGo,
};
