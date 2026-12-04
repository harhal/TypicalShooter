// Death ragdoll math (Docs/Features/Locomotion.md, R20).

#pragma once

#include "CoreMinimal.h"

struct FHitResult;

namespace DeathRagdoll
{
	/** Unit direction a hit pushes the body: a projectile's travel, or its normal for explosion hits (built pointing
	 * away from the center); zero without hit data. */
	TYPICALSHOOTER_API FVector PushDirection(const FHitResult& Hit);
}
