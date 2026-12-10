// What an enemy is doing right now, as one readable state (enemy tactics R2): shown by the coordination debug drawing
// and the Verbose log together with the last reason it changed its stand point.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Tactics/EnemyReposition.h"
#include "EnemyTacticalState.generated.h"

UENUM(BlueprintType)
enum class EEnemyTacticalState : uint8
{
	/** No target / no stand point yet. */
	Idle,
	/** Walking to its stand point. */
	Moving,
	/** At its stand point. */
	Holding,
	/** At its cover spot, hidden: crouched behind a half cover, behind a full one; holds fire (R8, R10). */
	InCover,
	/** In cover with the token: stood up / stepped to a peek point, firing (R10). */
	Peeking,
	/** Wounded: walking to the far edge of its band (R4). */
	Retreating,
	/** A hit staggered it: stands still, no attack (R3). */
	Staggered,
};

namespace EnemyTacticalState
{
	/** "HOLD (OutOfBand)": the state's short tag, then the last reposition reason unless None. */
	TYPICALSHOOTER_API FString Describe(EEnemyTacticalState State, EEnemyRepositionReason LastReason);
}
