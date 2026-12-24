// What collides with a flying shot or grenade, whatever collision profile its blueprint picks.

#pragma once

#include "CoreMinimal.h"

class UPrimitiveComponent;

namespace ShotCollision
{
	/** Projectiles pass through each other, block no sight and no camera, and nobody steps up on them. */
	TYPICALSHOOTER_API void Apply(UPrimitiveComponent& Collision);
}
