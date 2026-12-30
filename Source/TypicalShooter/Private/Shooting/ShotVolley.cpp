#include "Shooting/ShotVolley.h"

#include "Animation/CharacterActionAnimComponent.h"
#include "Animation/CharacterActionTags.h"
#include "GameFramework/Pawn.h"
#include "Shooting/ShotAim.h"
#include "Shooting/ShotProjectile.h"
#include "Shooting/WeaponKickComponent.h"
#include "Shooting/WeaponSpread.h"
#include "Stats/CharacterStats.h"

namespace ShotVolley
{
	TArray<AShotProjectile*> Fire(AActor& Shooter, const FShotVolley& Volley)
	{
		const FAttackStats& Stats = Volley.Stats;
		const FShotAim Aim = FShotAim::Compute(Shooter, Stats.FireEndDistance);
		const FVector AimDirection = FWeaponSpread::Deviate(
			ShotMath::AimDirection(Aim.Muzzle, Aim.AimPoint, Aim.ViewDirection), Volley.SpreadDegrees);

		FProjectileShotParams Params;
		Params.Damage = Stats.Damage;
		Params.Damage.Instigator = &Shooter;
		Params.Speed = Stats.ProjectileSpeed;
		Params.GravityScale = Stats.GravityScale;
		Params.MaxTravelDistance = Stats.FireEndDistance - Stats.FireStartDistance;
		Params.DamageLossPerHit = Stats.DamageLoss;
		Params.Curse = Volley.Curse; // R21, R22
		Params.Explosion = Volley.Explosion;
		Params.FuseTime = Volley.FuseTime;

		TArray<AShotProjectile*> Shots;
		for (const FVector& Direction : ShotMath::ProjectileDirections(AimDirection, Volley.Pattern, Stats.PatternScale))
		{
			FProjectileShotParams ProjectileParams = Params;
			const float Crit = CharacterStats::RollCritMultiplier(Volley.CritChance, Volley.CritDamage, FMath::FRand());
			ProjectileParams.Damage.Scale(Crit);
			ProjectileParams.Explosion.Damage.Scale(Crit);
			ProjectileParams.bCrit = Crit > 1.f;
			AShotProjectile* Shot = AShotProjectile::SpawnShot(Shooter.GetWorld(), Volley.ProjectileClass,
				ShotMath::SpawnTransform(Aim.Muzzle, Direction, Stats.FireStartDistance), ProjectileParams, &Shooter, Cast<APawn>(&Shooter));
			if (Shot)
			{
				Shots.Add(Shot);
			}
		}
		return Shots;
	}

	void PlayRecoil(const AActor& Shooter, const FAttackStats& Stats)
	{
		if (UWeaponKickComponent* Kick = Shooter.FindComponentByClass<UWeaponKickComponent>())
		{
			Kick->Kick(Stats.RecoilPitch, Stats.RecoilYaw);
		}
		if (UCharacterActionAnimComponent* Actions = Shooter.FindComponentByClass<UCharacterActionAnimComponent>())
		{
			Actions->PlayAction(CharacterActionTags::Action_Fire);
		}
	}
}
