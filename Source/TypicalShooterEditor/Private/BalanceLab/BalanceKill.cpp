#include "BalanceLab/BalanceKill.h"

#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceLabSettings.h"
#include "BalanceLab/BalanceSetup.h"
#include "BalanceLab/BalanceWeaponClock.h"
#include "Grenade/GrenadeStats.h"
#include "Stats/CharacterStats.h"

namespace BalanceKillPrivate
{
	/** Shots until the damage RollShot returns adds up to Health, MaxShots at most. */
	int32 CountShots(const float Health, const int32 MaxShots, const TFunctionRef<float()> RollShot)
	{
		const float Tolerance = UBalanceLabSettings::Get().HealthTolerance;
		float Left = Health;
		int32 Shots = 0;
		while (Left > Tolerance && Shots < MaxShots)
		{
			Left -= RollShot();
			++Shots;
		}
		return Shots;
	}

	/** Hits without crits that take Health down; Damage is above zero. */
	int32 CountHits(const float Health, const float Damage)
	{
		return FMath::Max(FMath::CeilToInt32((Health - UBalanceLabSettings::Get().HealthTolerance) / Damage), 1);
	}

	/** Shots of simulated kills, fewest first. */
	struct FKills
	{
		int32 WithoutCrits = 0;
		TArray<int32> Shots;

		int32 GetWorstTail() const { return Shots[UBalanceLabSettings::GetIndexAt(Shots.Num(), 1.f - UBalanceLabSettings::Get().TailShare)]; }

		/** Average of Value(shots) over the kills. */
		float Average(const TFunctionRef<float(int32)> Value) const
		{
			double Sum = 0.0;
			for (const int32 Count : Shots)
			{
				Sum += Value(Count);
			}
			return static_cast<float>(Sum / Shots.Num());
		}
	};

	/** Unset if the shots deal no damage. */
	TOptional<FKills> Simulate(const FBalanceWeapon& Weapon, const FCharacterStatValues& Bonuses, const FBalanceEnemy& Enemy,
		const FBalanceShotHits& Hits)
	{
		const float BodyDamage = Weapon.Stats.Damage.GetTotal();
		const float HeadDamage = BodyDamage * Enemy.HeadMultiplier;
		const float ShotDamage = BodyDamage * Hits.Body + HeadDamage * Hits.Head;
		if (ShotDamage <= 0.f)
		{
			return {};
		}
		const float Chance = Bonuses.Get(ECharacterStat::CritChance);
		const float CritDamage = Bonuses.Get(ECharacterStat::CritDamage);
		const UBalanceLabSettings& Settings = UBalanceLabSettings::Get();
		FRandomStream Random(Settings.Seed);
		auto RollShot = [&]
		{
			float Damage = 0.f;
			for (int32 Projectile = 0; Projectile < Hits.Body + Hits.Head; ++Projectile)
			{
				Damage += (Projectile < Hits.Body ? BodyDamage : HeadDamage) * CharacterStats::RollCritMultiplier(Chance, CritDamage, Random.FRand());
			}
			return Damage;
		};
		FKills Kills;
		Kills.WithoutCrits = CountHits(Enemy.Health, ShotDamage);
		// A negative Crit Damage can make a crit weaker than a plain hit.
		const int32 MaxShots = Kills.WithoutCrits * Settings.MaxShotsFactor;
		Kills.Shots.Reserve(Settings.NumKills);
		for (int32 Kill = 0; Kill < Settings.NumKills; ++Kill)
		{
			Kills.Shots.Add(CountShots(Enemy.Health, MaxShots, RollShot));
		}
		Kills.Shots.Sort();
		return Kills;
	}
}

FBalanceShotHits FBalanceShotHits::Make(const FBalanceWeapon& Weapon, const int32 Hitting, const int32 Head)
{
	const int32 Total = FMath::Clamp(Hitting, 0, Weapon.NumProjectiles);
	FBalanceShotHits Hits;
	Hits.Head = FMath::Clamp(Head, 0, Total);
	Hits.Body = Total - Hits.Head;
	return Hits;
}

TOptional<FBalanceShotsToKill> BalanceKill::GetShots(const FBalanceWeapon& Weapon, const FCharacterStatValues& Bonuses,
	const FBalanceEnemy& Enemy, const FBalanceShotHits& Hits)
{
	const TOptional<BalanceKillPrivate::FKills> Kills = BalanceKillPrivate::Simulate(Weapon, Bonuses, Enemy, Hits);
	if (!Kills.IsSet())
	{
		return {};
	}
	FBalanceShotsToKill Result;
	Result.WithoutCrits = Kills->WithoutCrits;
	Result.Average = Kills->Average([](const int32 Shots) { return static_cast<float>(Shots); });
	Result.WorstTail = Kills->GetWorstTail();
	return Result;
}

TOptional<FBalanceTimeToKill> BalanceKill::GetTime(const FBalanceWeapon& Weapon, const FCharacterStatValues& Bonuses,
	const FBalanceEnemy& Enemy, const FBalanceShotHits& Hits)
{
	const TOptional<BalanceKillPrivate::FKills> Kills = BalanceKillPrivate::Simulate(Weapon, Bonuses, Enemy, Hits);
	if (!Kills.IsSet())
	{
		return {};
	}
	// Times[N] = time of shot N + 1.
	TArray<float> Times;
	FBalanceWeaponClock Clock(Weapon);
	for (int32 Shot = 0; Shot < FMath::Max(Kills->WithoutCrits, Kills->Shots.Last()); ++Shot)
	{
		Times.Add(Clock.Fire());
	}
	FBalanceTimeToKill Result;
	Result.WithoutCrits = Times[Kills->WithoutCrits - 1];
	Result.Average = Kills->Average([&Times](const int32 Shots) { return Times[Shots - 1]; });
	Result.WorstTail = Times[Kills->GetWorstTail() - 1];
	const float MagazineSize = FMath::Max(Weapon.MagazineSize, 1);
	Result.Magazines = Kills->Average([MagazineSize](const int32 Shots) { return Shots / MagazineSize; });
	Result.SourceCharges = Result.Magazines * Weapon.NumChargedSources;
	return Result;
}

TOptional<int32> BalanceKill::GetGrenades(const FGrenadeParams& Grenade, const FCharacterStatValues& Bonuses, const FBalanceEnemy& Enemy)
{
	// Only the damage counts here: the bonus chance to crit is left out by taking it away.
	FCharacterStatValues NoCrits = Bonuses;
	NoCrits.Add(ECharacterStat::CritChance, -Bonuses.Get(ECharacterStat::CritChance));
	const float Damage = GrenadeStats::MakeSnapshot(Grenade, NoCrits, 1.f).Damage.GetTotal();
	return Damage > 0.f ? BalanceKillPrivate::CountHits(Enemy.Health, Damage) : TOptional<int32>();
}
