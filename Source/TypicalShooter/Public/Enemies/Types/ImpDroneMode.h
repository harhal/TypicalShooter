// Modes of the imp drone (enemy tactics R15) and the pure rule that moves between them: stealthy on the ground until it is
// close to the target or hurt, then flying (active) until it gets the attack token within dash reach, then the dash (and
// its explosion). It never goes back.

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

namespace ImpDroneModes
{
	struct FInput
	{
		EImpDroneMode Mode = EImpDroneMode::Stealth;
		float DistanceToTarget = 0.f;
		/** Took any damage. */
		bool bDamaged = false;
		/** The AI lets it attack (it holds the token). */
		bool bMayAttack = false;
		float ActivateDistance = 0.f;
		float DashDistance = 0.f;
	};

	TYPICALSHOOTER_API EImpDroneMode Next(const FInput& In);
}
