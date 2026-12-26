// Modes of the imp drone (enemy tactics R15): stealthy on the ground, then flying (active), then the dash and its explosion.
// Its behaviour tree and abilities move between them; every machine shows them.

#pragma once

#include "CoreMinimal.h"
#include "ImpDroneMode.generated.h"

UENUM(BlueprintType)
enum class EImpDroneMode : uint8
{
	/** Sneaks on the ground, wings folded, out of the target's sight; does not attack. */
	Stealth,
	/** Flies at the target, weaving in height and sideways. */
	Active,
	/** Hovers (telegraphed), dashes straight at the target, then the fuse and the explosion. */
	Dash,
};
