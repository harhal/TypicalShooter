#include "BalanceLab/BalanceFight.h"

#include "BalanceLab/BalanceEncounter.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceLabSettings.h"
#include "BalanceLab/BalanceSetup.h"
#include "Grenade/GrenadeStats.h"

FBalanceFight::FBalanceFight(const FBalanceSetupStats& InSetup, const FBalanceEncounterParams& InParams, FRandomStream& InRandom)
	: Setup(InSetup)
	, Params(InParams)
	, Random(InRandom)
	, Defence(InSetup.Bonuses.Get(ECharacterStat::Armor), InParams.bUseShield ? InSetup.Shield : TOptional<FShieldSnapshot>(), true)
	, Power(InSetup.Supply, InParams.PlayerHealth)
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
		const float NextAction = FMath::Max(FMath::Min(GetNextActionTime(), GetNextSupplyTime()), Time);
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
			UpdateSupply();
			Act();
		}
		UpdateSupply(); // what was just used or lost
	}
	return true;
}

void FBalanceFight::Rest(const float Delay)
{
	const float End = Time + Delay;
	Defence.Rest(Time, End);
	while (Time < End)
	{
		const float Next = FMath::Clamp(GetNextSupplyTime(), Time, End);
		if (const TOptional<FBalanceHit> Hit = Fire->Step(Next))
		{
			Time = Hit->Time;
			TakeHit(*Hit);
		}
		else
		{
			Time = Next;
		}
		UpdateSupply();
	}
	ExplosionTimes.RemoveAll([End](const float Explosion) { return Explosion < End; });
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
	const float NextShot = Weapon.IsSet() && !bWeaponWaits ? Weapon->GetNextShotTime() : UE_BIG_NUMBER;
	const float NextThrow = bGrenadeCharged ? GrenadeReady : UE_BIG_NUMBER;
	const float NextExplosion = ExplosionTimes.IsEmpty() ? UE_BIG_NUMBER : ExplosionTimes[0];
	return FMath::Min3(NextShot, NextExplosion, NextThrow);
}

float FBalanceFight::GetNextSupplyTime() const
{
	// Cooled down already and still uncharged, the grenade waits for a refill.
	const float GrenadeDue = !bGrenadeCharged && GrenadeReady > Time ? GrenadeReady : UE_BIG_NUMBER;
	return FMath::Min3(GrenadeDue, Defence.GetNextChangeTime(Time), Power.GetNextRefillTime());
}

void FBalanceFight::UpdateSupply()
{
	Defence.Advance(Time);
	Power.Update(Time, DamageTaken);
	// In the order the game charges the slots in.
	if (bWeaponWaits && Power.TryCharge(EReceiverSlot::Weapon))
	{
		bWeaponWaits = false;
		Weapon->Reload(Time);
	}
	if (!bGrenadeCharged && GrenadeReady <= Time)
	{
		bGrenadeCharged = Power.TryCharge(EReceiverSlot::Grenade);
	}
	if (Defence.NeedsCharge(Time) && Power.TryCharge(EReceiverSlot::Shield))
	{
		Defence.Charge(Time);
		Defence.Advance(Time);
	}
	Power.Update(Time, DamageTaken); // the sources just emptied
}

void FBalanceFight::Act()
{
	if (!ExplosionTimes.IsEmpty() && ExplosionTimes[0] <= Time)
	{
		Explode();
	}
	else if (bGrenadeCharged && GrenadeReady <= Time)
	{
		ThrowSeries();
	}
	else if (Weapon.IsSet() && !bWeaponWaits && Weapon->GetNextShotTime() <= Time)
	{
		Shoot();
	}
}

void FBalanceFight::Shoot()
{
	Weapon->Fire();
	bWeaponWaits = Weapon->HasJustEmptied();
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
		HurtGroup(Target + 1, Params.GrenadeTargets - 1, Blast);
	}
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
	GrenadeReady = Time + FMath::Max(Grenade.GetSeriesDuration() + Cooldown, UBalanceLabSettings::Get().GetFrameTime());
	bGrenadeCharged = false;
}

void FBalanceFight::Explode()
{
	ExplosionTimes.RemoveAt(0);
	HurtGroup(0, Params.GrenadeTargets, GrenadeDamage * RollCrit());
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
	return CharacterStats::RollCritMultiplier(Setup.Bonuses.Get(ECharacterStat::CritChance), Setup.Bonuses.Get(ECharacterStat::CritDamage),
		Random.FRand());
}
