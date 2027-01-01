#include "Shooting/ShotVolley.h"

#include "Animation/CharacterActionAnimComponent.h"
#include "Animation/CharacterActionTags.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Shooting/ShootingSettings.h"
#include "Shooting/ShotAim.h"
#include "Shooting/ShotProjectile.h"
#include "Shooting/WeaponKickComponent.h"
#include "Shooting/WeaponSpread.h"
#include "Stats/CharacterStats.h"

namespace ShotVolley
{
	namespace Private
	{
		FProjectileShotParams MakeParams(AActor& Shooter, const FShotVolley& Volley)
		{
			const FAttackStats& Stats = Volley.Stats;
			FProjectileShotParams Params;
			Params.Damage = Stats.Damage;
			Params.Damage.Instigator = &Shooter;
			Params.Speed = Stats.ProjectileSpeed;
			Params.GravityScale = Stats.GravityScale;
			Params.MaxTravelDistance = Stats.FireEndDistance - Stats.FireStartDistance;
			Params.DamageLossPerHit = Stats.DamageLoss;
			Params.Curse = Volley.Curse; // R21, R22
			Params.Push = Volley.Push;
			Params.Explosion = Volley.Explosion;
			Params.FuseTime = Volley.FuseTime;
			return Params;
		}

		/** The pattern around Direction; the first MaxShots projectiles of it. */
		TArray<AShotProjectile*> Spawn(AActor& Shooter, const FShotVolley& Volley, const FProjectileShotParams& Params, const FVector& Origin,
			const FVector& Direction, const float StartDistance, const int32 MaxShots)
		{
			TArray<AShotProjectile*> Shots;
			for (const FVector& Each : ShotMath::ProjectileDirections(Direction, Volley.Pattern, Volley.Stats.PatternScale))
			{
				if (Shots.Num() >= MaxShots)
				{
					break;
				}
				FProjectileShotParams ProjectileParams = Params;
				const float Crit = CharacterStats::RollCritMultiplier(Volley.CritChance, Volley.CritDamage, FMath::FRand());
				ProjectileParams.Damage.Scale(Crit);
				ProjectileParams.Explosion.Damage.Scale(Crit);
				ProjectileParams.bCrit = Crit > 1.f;
				AShotProjectile* Shot = AShotProjectile::SpawnShot(Shooter.GetWorld(), Volley.ProjectileClass,
					ShotMath::SpawnTransform(Origin, Each, StartDistance), ProjectileParams, &Shooter, Cast<APawn>(&Shooter));
				if (Shot)
				{
					Shots.Add(Shot);
				}
			}
			return Shots;
		}
	}

	TArray<AShotProjectile*> Fire(AActor& Shooter, const FShotVolley& Volley)
	{
		const FShotAim Aim = FShotAim::Compute(Shooter, Volley.Stats.FireEndDistance);
		const FVector AimDirection = FWeaponSpread::Deviate(
			ShotMath::AimDirection(Aim.Muzzle, Aim.AimPoint, Aim.ViewDirection), Volley.SpreadDegrees);
		return Private::Spawn(Shooter, Volley, Private::MakeParams(Shooter, Volley), Aim.Muzzle, AimDirection,
			Volley.Stats.FireStartDistance, Volley.Pattern.GetNumProjectiles());
	}

	TArray<AShotProjectile*> FireFrom(AActor& Shooter, const FShotVolley& Volley, const FVector& Location, const FVector& Direction,
		AActor* Ignored, const int32 MaxShots)
	{
		FProjectileShotParams Params = Private::MakeParams(Shooter, Volley);
		Params.Ignored = Ignored;
		return Private::Spawn(Shooter, Volley, Params, Location, Direction, 0.f, MaxShots);
	}

	int32 GetRoom(const AActor& Shooter)
	{
		int32 Room = GetDefault<UShootingSettings>()->MaxLivingProjectiles;
		for (TActorIterator<AShotProjectile> It(Shooter.GetWorld()); It && Room > 0; ++It)
		{
			Room -= It->GetOwner() == &Shooter ? 1 : 0;
		}
		return Room;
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
