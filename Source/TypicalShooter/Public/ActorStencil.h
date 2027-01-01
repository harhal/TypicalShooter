// Marks everything seen of an actor in the custom stencil, from which the post process draws outlines.

#pragma once

#include "CoreMinimal.h"

class AActor;

namespace ActorStencil
{
	/** 0: not marked. Collision shapes are left alone. */
	TYPICALSHOOTER_API void Set(const AActor& Actor, int32 Value);
}
