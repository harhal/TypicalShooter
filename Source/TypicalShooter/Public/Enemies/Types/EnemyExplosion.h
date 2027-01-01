// A radial explosion of an enemy (the imp drone's blast, the caster's mark): the grenade's radial damage with falloff,
// walls (Visibility) stop it, it hurts everyone with a damage receiver in the radius - the player and other enemies.

#pragma once

#include "CoreMinimal.h"

struct FHitPush;
class AActor;
class UWorld;

namespace EnemyExplosion
{
	/** Server: Damage (physical, before falloff; at the edge EdgeShare of it) to every receiver within Radius of Center.
	 *  Push is in the centre too and falls off the same way. Source is the instigator: the blast neither hurts it nor is stopped by it. */
	TYPICALSHOOTER_API void Explode(UWorld& World, const FVector& Center, float Radius, float Damage, AActor* Source, float EdgeShare,
		const FHitPush& Push);
}
