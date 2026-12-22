#include "BalanceLab/BalanceFight.h"

#include "BalanceLab/BalanceEncounter.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceSetup.h"
#include "Grenade/GrenadeStats.h"

namespace BalanceFightPrivate
{
	/** Health left by float rounding counts as none. */
	constexpr float HealthTolerance = 0.001f;
	/** A grenade without a cooldown is thrown again on the next frame. */
	constexpr float MinGrenadeInterval = 1.f / 60.f;
}

FBalanceFight::FBalanceFight(const FBalanceSetupStats& InSetup, const FBalanceEncounterParams& InParams, FRandomStream& InRandom)
	: Setup(InSetup)
	, Params(InParams)
	, Random(InRandom)
	, Defence(InSetup.Bonuses.Get(ECharacterStat::Armor), InParams.bUseShield ? InSetup.Shield : TOptional<FShieldSnapshot>())
{
	if (Setup.Weapon.IsSet())
	{
		Weapon.Emplace(*Setup.Weapon);
	}
	if (Setup.Grenade.IsSet() && Params.bUseGrenade)
	{
		GrenadeReady = 0.f;
		constexpr float NoCrit = 1.f; // rolled per grenade
		GrenadeDamage = GrenadeStats::MakeSnapshot(*Setup.Grenade, Setup.Bonuses, NoCrit).Damage.GetTotal();
	}
}

bool FBalanceFight::FightWave(const TArray<FBalanceEnemy>& Wave)
{
	Enemies = Wave;
	Fire.Emplace(Enemies, Time);
	Health.Reset();
	for (const FBalanceEnemy& Enemy : Enemies)
	{
		Health.Add(Enemy.Health);
	}
	if (Weapon.IsSet())
	{
		Weapon->WaitUntil(Time);
	}
	while (FindAlive() != INDEX_NONE)
	{
		const float NextAction = FMath::Max(GetNextActionTime(), Time);
		if (const TOptional<FBalanceHit> Hit = Fire->Step(FMath::Min(NextAction, Params.MaxTime)))
		{
			Time = Hit->Time;
			TakeHit(*Hit);
		}
		else if (NextAction >= Params.MaxTime)
		{
			Time = Params.MaxTime;
			return false;
		}
		else
		{
			Time = NextAction;
			Act();
		}
	}
	return true;
}

void FBalanceFight::Rest(const float Delay)
{
	const float End = Time + Delay;
	Defence.Rest(Time, End);
	while (const TOptional<FBalanceHit> Hit = Fire->Step(End))
	{
		TakeHit(*Hit);
	}
	ExplosionTimes.RemoveAll([End](const float Explosion) { return Explosion < End; });
	Time = End;
}

void FBalanceFight::TakeHit(const FBalanceHit& Hit)
{
	if (Random.FRand() < Params.EnemyAccuracy)
	{
		DamageTaken += Defence.TakeHit(Hit.Time, *Hit.Damage);
	}
}

float FBalanceFight::GetNextActionTime() const
{
	const float NextShot = Weapon.IsSet() ? Weapon->GetNextShotTime() : UE_BIG_NUMBER;
	const float NextExplosion = ExplosionTimes.IsEmpty() ? UE_BIG_NUMBER : ExplosionTimes[0];
	return FMath::Min3(NextShot, NextExplosion, GrenadeReady);
}

void FBalanceFight::Act()
{
	if (!ExplosionTimes.IsEmpty() && ExplosionTimes[0] <= Time)
	{
		Explode();
	}
	else if (GrenadeReady <= Time)
	{
		ThrowSeries();
	}
	else
	{
		Shoot();
	}
}

void FBalanceFight::Shoot()
{
	Weapon->Fire();
	const int32 Target = FindAlive();
	const float Base = Setup.Weapon->Stats.Damage.GetTotal();
	float Dealt = 0.f;
	for (int32 Projectile = 0; Projectile < Setup.Weapon->NumProjectiles; ++Projectile)
	{
		if (Random.FRand() < Params.PlayerAccuracy)
		{
			const bool bHead = Random.FRand() < Params.HeadShare;
			Dealt += Base * (bHead ? Enemies[Target].HeadMultiplier : 1.f) * RollCrit();
		}
	}
	HurtEnemy(Target, Dealt);
}

void FBalanceFight::ThrowSeries()
{
	const FGrenadeParams& Grenade = *Setup.Grenade;
	for (int32 Throw = 0; Throw < FMath::Max(Grenade.ThrowsPerSeries, 1); ++Throw)
	{
		for (int32 Point = 0; Point < Grenade.Pattern.GetNumProjectiles(); ++Point)
		{
			ExplosionTimes.Add(Time + Throw * Grenade.ThrowInterval + Grenade.FuseTime);
		}
	}
	ExplosionTimes.Sort();
	// The cooldown counts from the end of the series (receiver abilities R16).
	const float Cooldown = CharacterStats::Cooldown(Grenade.Cooldown, Setup.Bonuses.Get(ECharacterStat::GrenadeCooldown));
	GrenadeReady = Time + FMath::Max(Grenade.GetSeriesDuration() + Cooldown, BalanceFightPrivate::MinGrenadeInterval);
}

void FBalanceFight::Explode()
{
	ExplosionTimes.RemoveAt(0);
	const float Dealt = GrenadeDamage * RollCrit();
	int32 Target = FindAlive();
	for (int32 Caught = 0; Caught < Params.GrenadeTargets && Target != INDEX_NONE; ++Caught)
	{
		HurtEnemy(Target, Dealt);
		Target = FindAlive(Target + 1);
	}
}

void FBalanceFight::HurtEnemy(const int32 Id, const float Amount)
{
	Health[Id] -= Amount;
	if (Health[Id] <= BalanceFightPrivate::HealthTolerance)
	{
		Fire->Kill(Id, Time);
	}
}

int32 FBalanceFight::FindAlive(int32 Id) const
{
	for (; Id < Enemies.Num(); ++Id)
	{
		if (Fire->IsAlive(Id))
		{
			return Id;
		}
	}
	return INDEX_NONE;
}

float FBalanceFight::RollCrit() const
{
	return CharacterStats::RollCritMultiplier(Setup.Bonuses.Get(ECharacterStat::CritChance), Setup.Bonuses.Get(ECharacterStat::CritDamage),
		Random.FRand());
}
