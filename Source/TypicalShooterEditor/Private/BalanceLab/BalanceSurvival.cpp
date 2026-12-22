#include "BalanceLab/BalanceSurvival.h"

#include "BalanceLab/BalanceDefence.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceEnemyFire.h"

namespace BalanceSurvivalPrivate
{
	constexpr int32 NumFights = 1000;
	constexpr int32 Seed = 1;
	/** Health left by float rounding counts as none. */
	constexpr float HealthTolerance = 0.001f;

	/** Shots of the whole fight: the player does not answer, so they are the same in every one. */
	TArray<float> CollectShots(const FBalanceEnemy& Enemy, const int32 Count, const float MaxTime)
	{
		FBalanceEnemyFire Fire(Enemy, Count);
		TArray<float> Shots;
		while (Fire.GetTime() < MaxTime)
		{
			Shots.Append(Fire.Advance());
		}
		return Shots;
	}

	/** Time of death in one fight, MaxTime if the player lives. */
	float Fight(const TArray<float>& Shots, const FBalanceWeapon& Attack, FBalanceDefence Defence, const FBalanceSurvivalParams& Params,
		FRandomStream& Random)
	{
		float Health = Params.PlayerHealth;
		for (const float Time : Shots)
		{
			for (int32 Projectile = 0; Projectile < Attack.NumProjectiles; ++Projectile)
			{
				if (Random.FRand() < Params.EnemyAccuracy)
				{
					Health -= Defence.TakeHit(Time, Attack.Stats.Damage);
				}
			}
			if (Health <= HealthTolerance)
			{
				return FMath::Min(Time, Params.MaxTime);
			}
		}
		return Params.MaxTime;
	}
}

FBalanceSurvival BalanceSurvival::GetPlayerDeath(const FBalanceEnemy& Enemy, const int32 Count, const FBalanceSetupStats& Setup,
	const FBalanceSurvivalParams& Params)
{
	using namespace BalanceSurvivalPrivate;
	const TArray<float> Shots = CollectShots(Enemy, Count, Params.MaxTime);
	const FBalanceDefence Defence(Setup.Bonuses.Get(ECharacterStat::Armor), Params.bUseShield ? Setup.Shield : TOptional<FShieldSnapshot>());
	FRandomStream Random(Seed);
	TArray<float> Deaths;
	Deaths.Reserve(NumFights);
	for (int32 Index = 0; Index < NumFights; ++Index)
	{
		Deaths.Add(Fight(Shots, Enemy.Attack, Defence, Params, Random));
	}
	Deaths.Sort();
	auto GetShare = [&Deaths, &Params](const int32 Percent)
	{
		const float Death = Deaths[NumFights * Percent / 100 - 1];
		return Death < Params.MaxTime ? Death : TOptional<float>();
	};
	FBalanceSurvival Result;
	Result.Worst10Percent = GetShare(10);
	Result.Median = GetShare(50);
	Result.Best10Percent = GetShare(90);
	return Result;
}
