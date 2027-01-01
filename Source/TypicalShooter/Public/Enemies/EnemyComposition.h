// What an enemy is made of (DeathEffects, CorporateEcosystem D1): how it dies and what can be taken from it.

#pragma once

#include "CoreMinimal.h"
#include "EnemyComposition.generated.h"

UENUM(BlueprintType)
enum class EEnemyComposition : uint8
{
	/** Not chosen: a mistake in the blueprint. */
	None,
	/** Falls apart into a pile of scrap. */
	Robot,
	/** Burns away, nothing is left. */
	Demon,
};
