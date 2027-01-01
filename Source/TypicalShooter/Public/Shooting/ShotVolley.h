// One shot of any weapon: the projectiles of its pattern leave the shooter's muzzle towards the aim point. Shared by the attacks
// that read attributes (enemies) and the ones that read an item's build.

#pragma once

#include "CoreMinimal.h"
#include "Curses/CurseBehavior.h"
#include "Shooting/AttackTypes.h"
#include "Shooting/ShotExplosion.h"
#include "Shooting/ShotPattern.h"
#include "StructUtils/InstancedStruct.h"

class AShotProjectile;

struct FShotVolley
{
	FAttackStats Stats;
	FShotPattern Pattern;
	TSubclassOf<AShotProjectile> ProjectileClass;
	TInstancedStruct<FCurseBehavior> Curse;
	/** Of every projectile, never scaled by its crit. */
	FHitPush Push;
	/** Of every projectile; its crit scales it too. */
	FShotExplosion Explosion;
	/** Of grenades, seconds. */
	float FuseTime = 0.f;
	/** Percent, like the character stats; every projectile rolls its own crit. */
	float CritChance = 0.f;
	float CritDamage = 0.f;
	/** The whole pattern is deviated by up to this. */
	float SpreadDegrees = 0.f;
};

namespace ShotVolley
{
	/** Server: spawns the projectiles and returns them. */
	TYPICALSHOOTER_API TArray<AShotProjectile*> Fire(AActor& Shooter, const FShotVolley& Volley);

	/** Server: the same shot from Location towards Direction, not from the muzzle; no more than MaxShots projectiles, none of which
	 *  hits Ignored. */
	TYPICALSHOOTER_API TArray<AShotProjectile*> FireFrom(AActor& Shooter, const FShotVolley& Volley, const FVector& Location,
		const FVector& Direction, AActor* Ignored, int32 MaxShots);

	/** Projectiles the shooter's linked weapons may still fire now (ItemUpgrades R50). */
	TYPICALSHOOTER_API int32 GetRoom(const AActor& Shooter);

	/** Kicks the shooter's aim (R12) and plays its shot animation, if it has the components. */
	TYPICALSHOOTER_API void PlayRecoil(const AActor& Shooter, const FAttackStats& Stats);
}
