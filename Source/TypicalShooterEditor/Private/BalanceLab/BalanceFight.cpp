#include "BalanceLab/BalanceFight.h"

#include "BalanceLab/BalanceEncounter.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceLabSettings.h"
#include "BalanceLab/BalanceSetup.h"
#include "Stats/CharacterStats.h"

FBalanceFight::FBalanceFight(const FBalanceSetupStats& InSetup, const FBalanceEncounterParams& InParams, FRandomStream& InRandom)
	: Setup(InSetup)
	, Params(InParams)
	, Random(InRandom)
	, Defence(InSetup, InParams.bUseShield)
{
	if (Setup.Weapon.IsSet())
	{
		Weapon.Emplace(*Setup.Weapon);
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
		const float NextShot = Weapon.IsSet() ? FMath::Max(Weapon->GetNextShotTime(), Time) : UE_BIG_NUMBER;
		if (const TOptional<FBalanceHit> Hit = Fire->Step(FMath::Min(NextShot, Params.MaxTime)))
		{
			TakeHit(*Hit);
		}
		else if (NextShot >= Params.MaxTime)
		{
			Time = Params.MaxTime;
			return false;
		}
		else
		{
			Time = NextShot;
			Shoot();
		}
	}
	return true;
}

void FBalanceFight::Rest(const float Delay)
{
	const float End = Time + Delay;
	while (const TOptional<FBalanceHit> Hit = Fire->Step(End))
	{
		TakeHit(*Hit);
	}
	Time = End;
}

void FBalanceFight::TakeHit(const FBalanceHit& Hit)
{
	Time = Hit.Time;
	if (Random.FRand() < Params.EnemyAccuracy)
	{
		DamageTaken += Defence.TakeHit(Time, *Hit.Damage);
	}
}

void FBalanceFight::Shoot()
{
	Weapon->Fire();
	const int32 Target = FindAlive();
	float Dealt = 0.f;
	float Blast = 0.f;
	for (int32 Projectile = 0; Projectile < Setup.Weapon->NumProjectiles; ++Projectile)
	{
		if (Random.FRand() < Params.PlayerAccuracy)
		{
			const bool bHead = Random.FRand() < Params.HeadShare;
			const float Crit = RollCrit();
			Dealt += Setup.Weapon->GetHitDamage(bHead ? Enemies[Target].HeadMultiplier : 1.f) * Crit;
			Blast += Setup.Weapon->ExplosionDamage * Crit;
		}
	}
	HurtEnemy(Target, Dealt);
	if (Blast > 0.f)
	{
		HurtGroup(Target + 1, Params.ExplosionTargets - 1, Blast);
	}
}

void FBalanceFight::HurtGroup(const int32 Id, const int32 Count, const float Amount)
{
	int32 Target = FindAlive(Id);
	for (int32 Caught = 0; Caught < Count && Target != INDEX_NONE; ++Caught)
	{
		HurtEnemy(Target, Amount);
		Target = FindAlive(Target + 1);
	}
}

void FBalanceFight::HurtEnemy(const int32 Id, const float Amount)
{
	Health[Id] -= Amount;
	if (Health[Id] <= UBalanceLabSettings::Get().HealthTolerance)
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
	return CharacterStats::RollCritMultiplier(Setup.Weapon->CritChance, Setup.Weapon->CritDamage, Random.FRand());
}
