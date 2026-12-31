// What a projectile tells whoever fired it (ItemUpgrades R42): it hit something, exploded, killed somebody or flew its whole way.

#pragma once

#include "CoreMinimal.h"

class AActor;
class AShotProjectile;

enum class EShotEvent : uint8
{
	Hit,
	Explosion,
	/** By the hit or by the explosion. */
	Kill,
	/** The end of its range; it has hit nobody. */
	Limit,
};

struct FShotEvent
{
	EShotEvent Kind = EShotEvent::Hit;
	/** The projectile, the centre of the explosion or whoever was killed. */
	FVector Location = FVector::ZeroVector;
	/** Of the surface that was hit; zero without one. */
	FVector Normal = FVector::ZeroVector;
	/** Of the flight; of a kill by an explosion: away from its centre. */
	FVector Direction = FVector::ZeroVector;
	/** Who takes damage from it and was hit or killed; null for the world. */
	AActor* Target = nullptr;
	/** Damage of the shot or, of an explosion and its kills, at its centre. */
	float Damage = 0.f;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FShotEventDelegate, const FShotEvent&);
