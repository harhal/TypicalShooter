#include "BalanceLab/BalanceKill.h"

#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceSetup.h"
#include "Stats/CharacterStats.h"

namespace BalanceKillPrivate
{
	constexpr int32 NumKills = 4000;
	constexpr int32 Seed = 1;
	/** Health left by float rounding counts as none. */
	constexpr float HealthTolerance = 0.001f;

	/** Shots until the damage RollShot returns adds up to Health, MaxShots at most. */
	int32 CountShots(const float Health, const int32 MaxShots, const TFunctionRef<float()> RollShot)
	{
		float Left = Health;
		int32 Shots = 0;
		while (Left > HealthTolerance && Shots < MaxShots)
		{
			Left -= RollShot();
			++Shots;
		}
		return Shots;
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
	using namespace BalanceKillPrivate;
	const float BodyDamage = Weapon.Stats.Damage.GetTotal();
	const float HeadDamage = BodyDamage * Enemy.HeadMultiplier;
	const float ShotDamage = BodyDamage * Hits.Body + HeadDamage * Hits.Head;
	if (ShotDamage <= 0.f)
	{
		return {};
	}
	FBalanceShotsToKill Result;
	Result.WithoutCrits = FMath::Max(FMath::CeilToInt32((Enemy.Health - HealthTolerance) / ShotDamage), 1);

	const float Chance = Bonuses.Get(ECharacterStat::CritChance);
	const float CritDamage = Bonuses.Get(ECharacterStat::CritDamage);
	FRandomStream Random(Seed);
	auto RollShot = [&]
	{
		float Damage = 0.f;
		for (int32 Projectile = 0; Projectile < Hits.Body + Hits.Head; ++Projectile)
		{
			Damage += (Projectile < Hits.Body ? BodyDamage : HeadDamage) * CharacterStats::RollCritMultiplier(Chance, CritDamage, Random.FRand());
		}
		return Damage;
	};
	// A negative Crit Damage can make a crit weaker than a plain hit; ten times the crit-free number is plenty.
	const int32 MaxShots = Result.WithoutCrits * 10;
	TArray<int32> Kills;
	Kills.Reserve(NumKills);
	int64 Sum = 0;
	for (int32 Kill = 0; Kill < NumKills; ++Kill)
	{
		Sum += Kills.Add_GetRef(CountShots(Enemy.Health, MaxShots, RollShot));
	}
	Kills.Sort();
	Result.Average = static_cast<float>(static_cast<double>(Sum) / NumKills);
	Result.Worst10Percent = Kills[NumKills * 9 / 10 - 1];
	return Result;
}
