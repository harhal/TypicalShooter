// Weak spots of enemies (enemy tactics R23, R24): a zone multiplies a projectile's damage (its crit is already rolled at
// the shot, so damage x zone x crit), and one projectile wounds an enemy once - the strongest zone it touched, else the
// body. Pure functions; UEnemyWeakSpotComponent and the projectile use them.

#pragma once

#include "CoreMinimal.h"
#include "Shooting/ShotDamage.h"
#include "EnemyWeakSpots.generated.h"

UENUM(BlueprintType)
enum class EEnemyWeakSpotKind : uint8
{
	Head,
	/** A type's own vulnerable part (drone tank, hacker antenna...); its hit may trigger a reaction (R25). */
	Core,
};

/** One part of an enemy a projectile touched: a zone index of its owner, or INDEX_NONE for the body. */
struct FEnemyHitPart
{
	int32 Zone = INDEX_NONE;
	float Multiplier = 1.f;
};

namespace EnemyWeakSpots
{
	/** The project's multiplier of Kind (UEnemyWeakSpotSettings). */
	TYPICALSHOOTER_API float DefaultMultiplier(EEnemyWeakSpotKind Kind);

	/** Damage x Multiplier, every damage type. */
	TYPICALSHOOTER_API FShotDamage ScaleForZone(const FShotDamage& Damage, float Multiplier);

	/** The part that takes the hit: the zone with the highest multiplier, else the body; unset when Parts is empty. */
	TYPICALSHOOTER_API TOptional<FEnemyHitPart> PickHit(TConstArrayView<FEnemyHitPart> Parts);
}
