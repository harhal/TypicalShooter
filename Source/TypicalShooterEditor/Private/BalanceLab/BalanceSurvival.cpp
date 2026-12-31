#include "BalanceLab/BalanceSurvival.h"

#include "BalanceLab/BalanceDefence.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceEnemyFire.h"
#include "BalanceLab/BalanceSetup.h"

namespace BalanceSurvivalPrivate
{
	/** Hits of the whole fight if none missed: the player does not answer, so they are the same in every one. */
	TArray<FBalanceHit> CollectHits(const TArray<FBalanceEnemy>& Group, const float MaxTime)
	{
		FBalanceEnemyFire Fire(Group);
		TArray<FBalanceHit> Hits;
		while (const TOptional<FBalanceHit> Hit = Fire.Step(MaxTime))
		{
			Hits.Add(*Hit);
		}
		return Hits;
	}

	/** Time of death in one fight, MaxTime if the player lives. */
	float Fight(const TArray<FBalanceHit>& Hits, FBalanceDefence Defence, const FBalanceSurvivalParams& Params,
		FRandomStream& Random)
	{
		float Health = Params.PlayerHealth;
		for (const FBalanceHit& Hit : Hits)
		{
			if (Random.FRand() < Params.EnemyAccuracy)
			{
				Health -= Defence.TakeHit(Hit.Time, *Hit.Damage);
			}
			if (Health <= UBalanceLabSettings::Get().HealthTolerance)
			{
				return FMath::Min(Hit.Time, Params.MaxTime);
			}
		}
		return Params.MaxTime;
	}
}

FBalanceSurvival BalanceSurvival::GetPlayerDeath(const FBalanceEnemy& Enemy, const int32 Count, const FBalanceSetupStats& Setup,
	const FBalanceSurvivalParams& Params)
{
	using namespace BalanceSurvivalPrivate;
	TArray<FBalanceEnemy> Group; // the hits point to its damage
	Group.Init(Enemy, FMath::Max(Count, 0));
	const TArray<FBalanceHit> Hits = CollectHits(Group, Params.MaxTime);
	const FBalanceDefence Defence(Setup.Bonuses.Get(ECharacterStat::Armor), Params.bUseShield ? Setup.Shield : TOptional<FShieldSnapshot>());
	const UBalanceLabSettings& Settings = UBalanceLabSettings::Get();
	const int32 NumFights = Settings.NumSurvivalFights;
	FRandomStream Random(Settings.Seed);
	TArray<float> Deaths;
	Deaths.Reserve(NumFights);
	for (int32 Index = 0; Index < NumFights; ++Index)
	{
		Deaths.Add(Fight(Hits, Defence, Params, Random));
	}
	Deaths.Sort();
	auto GetShare = [&Deaths, &Params](const float Share)
	{
		const float Death = Deaths[UBalanceLabSettings::GetIndexAt(Deaths.Num(), Share)];
		return Death < Params.MaxTime ? Death : TOptional<float>();
	};
	FBalanceSurvival Result;
	Result.WorstTail = GetShare(Settings.TailShare);
	Result.Median = GetShare(1.f / 2.f);
	Result.BestTail = GetShare(1.f - Settings.TailShare);
	return Result;
}
