#include "BalanceLab/BalanceEnemyAttack.h"

#include "BalanceLab/BalanceLabSettings.h"
#include "BalanceLab/BalanceSetup.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyCaster.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemyHacker.h"
#include "Enemies/Types/EnemyHazardZone.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Grenade/GrenadeTypes.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/ShootingTags.h"

namespace BalanceEnemyAttacksPrivate
{
	/** Bursts of the attack ability: every projectile is a hit. */
	FBalanceAttackCycle MakeShooting(const AEnemyCharacter& Enemy, const int32 Level)
	{
		TArray<FAttackStatBonus> BaseStats = Enemy.AttackStats;
		for (FAttackStatBonus& Stat : BaseStats)
		{
			Stat.Value *= GetDefault<UEnemyLevelSettings>()->GetAttackMultiplier(Stat.Attribute, Level);
		}
		const FAttackStats Stats = BalanceSetup::ResolveAttack(BaseStats);
		const int32 NumProjectiles = Enemy.AttackAbility.GetDefaultObject()->Pattern.GetNumProjectiles();
		FBalanceAttackCycle Cycle;
		Cycle.Damage = Stats.Damage;
		for (int32 Shot = 0; Shot < Stats.ShotsPerBurst; ++Shot)
		{
			for (int32 Projectile = 0; Projectile < NumProjectiles; ++Projectile)
			{
				Cycle.HitTimes.Add(Shot * Stats.ShotInterval);
			}
		}
		Cycle.Length = FMath::Max(Stats.ShotsPerBurst - 1, 0) * Stats.ShotInterval + Stats.BurstInterval;
		return Cycle;
	}

	FBalanceAttackCycle MakeCycle(const float Damage, const int32 Level)
	{
		FBalanceAttackCycle Cycle;
		Cycle.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(Level));
		return Cycle;
	}

	/** Damage steps Interval apart from Start on, the last one no later than Start + Duration. */
	void AddSteps(FBalanceAttackCycle& Cycle, const float Start, const float Duration, const float Interval)
	{
		const int32 NumSteps = FMath::FloorToInt32(Duration / Interval + KINDA_SMALL_NUMBER);
		for (int32 Step = 1; Step <= NumSteps; ++Step)
		{
			Cycle.HitTimes.Add(Start + Step * Interval);
		}
	}

	/** Crouch, lunge, bite, recover. The dog stays next to a standing player: its lunges are the shortest. */
	FBalanceAttackCycle MakeBite(const AEnemyCyberDog& Dog, const int32 Level)
	{
		FBalanceAttackCycle Cycle = MakeCycle(Dog.BiteDamage, Level);
		Cycle.HitTimes = { Dog.WindUpTime + Dog.MinLungeTime };
		Cycle.Length = Cycle.HitTimes[0] + Dog.RecoverTime;
		return Cycle;
	}

	/** Hover, dash from its full reach, fuse, blast at contact distance. */
	FBalanceAttackCycle MakeBlast(const AEnemyImpDrone& Drone, const int32 Level)
	{
		FRadialDamageExplosion Blast;
		Blast.EdgeDamageShare = Drone.ExplosionEdgeShare;
		const float Share = Blast.GetShare(Drone.ContactDistance, Drone.ExplosionRadius);
		const float DashTime = FMath::Clamp((Drone.DashDistance - Drone.ContactDistance) / Drone.DashSpeed, 0.f, Drone.MaxDashTime);
		FBalanceAttackCycle Cycle = MakeCycle(Drone.ExplosionDamage * Share, Level);
		Cycle.HitTimes = { Drone.DashWindUp + DashTime + Drone.FuseTime };
		Cycle.Length = Cycle.HitTimes[0];
		Cycle.bOnce = true;
		return Cycle;
	}

	/** The mark burns on while the caster already waits for the next cast. */
	FBalanceAttackCycle MakeCast(const AEnemyCaster& Caster, const int32 Level)
	{
		const TSubclassOf<AEnemyHazardZone> ZoneClass = Caster.ZoneClass ? Caster.ZoneClass : TSubclassOf<AEnemyHazardZone>(AEnemyHazardZone::StaticClass());
		const float Interval = FMath::Max(ZoneClass.GetDefaultObject()->DamageInterval, UBalanceLabSettings::Get().MinInterval);
		FBalanceAttackCycle Cycle = MakeCycle(Caster.ZoneDamagePerSecond * Interval, Level);
		AddSteps(Cycle, Caster.MarkDelay, Caster.ZoneTime, Interval);
		Cycle.CommitTime = Caster.MarkDelay;
		Cycle.Length = Caster.MarkDelay + Caster.CastCooldown;
		return Cycle;
	}

	FBalanceAttackCycle MakeChannel(const AEnemyHacker& Hacker, const int32 Level)
	{
		FBalanceAttackCycle Cycle = MakeCycle(Hacker.ChannelDamagePerSecond * Hacker.DamageInterval, Level);
		AddSteps(Cycle, 0.f, Hacker.ChannelTime, Hacker.DamageInterval);
		Cycle.Length = Hacker.ChannelTime + Hacker.ChannelCooldown;
		return Cycle;
	}
}

FBalanceAttackCycle BalanceEnemyAttacks::Resolve(const AEnemyCharacter& Defaults, const int32 Level)
{
	using namespace BalanceEnemyAttacksPrivate;
	if (const AEnemyCyberDog* Dog = Cast<AEnemyCyberDog>(&Defaults))
	{
		return MakeBite(*Dog, Level);
	}
	if (const AEnemyImpDrone* Drone = Cast<AEnemyImpDrone>(&Defaults))
	{
		return MakeBlast(*Drone, Level);
	}
	if (const AEnemyCaster* Caster = Cast<AEnemyCaster>(&Defaults))
	{
		return MakeCast(*Caster, Level);
	}
	if (const AEnemyHacker* Hacker = Cast<AEnemyHacker>(&Defaults))
	{
		return MakeChannel(*Hacker, Level);
	}
	return Defaults.AttackAbility ? MakeShooting(Defaults, Level) : FBalanceAttackCycle();
}
