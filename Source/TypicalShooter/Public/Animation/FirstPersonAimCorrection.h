// First person aim correction (Docs/Features/Locomotion.md, R13): the arms copy the full body pose, which holds the
// weapon off the view direction (body animation + FP warp rig). The arms anim instance measures the held weapon's
// barrel pitch every frame and turns the arms by a correction that brings it to the look pitch. Pure math.

#pragma once

#include "CoreMinimal.h"

namespace FirstPersonAimCorrection
{
	/** Next correction, degrees (positive raises the barrel): moves by the barrel's error against the look pitch
	 * (Alpha = DeltaTime * Speed, at most 1), clamped to +-MaxCorrection. BarrelPitch already includes Correction. */
	TYPICALSHOOTER_API float Step(float Correction, float LookPitch, float BarrelPitch, float DeltaTime, float Speed, float MaxCorrection);

	/** Rotation by Angle degrees of pitch about the view's right axis, expressed in the space of a component rotated by
	 * ComponentRotation (for a component-space additive bone rotation). */
	TYPICALSHOOTER_API FQuat ToComponentSpace(const FRotator& ViewRotation, const FQuat& ComponentRotation, float Angle);
}
