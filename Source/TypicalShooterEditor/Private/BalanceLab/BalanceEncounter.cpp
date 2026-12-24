#include "BalanceLab/BalanceEncounter.h"

#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceFight.h"
#include "BalanceLab/BalanceSetup.h"
#include "Enemies/EnemyCharacter.h"

namespace BalanceEncounterPrivate
{
	TArray<FBalanceEnemy> ResolveWave(const FEnemyWave& Wave, const int32 Level)
	{
		TArray<FBalanceEnemy> Enemies;
		for (const FEnemyWaveEntry& Entry : Wave.Enemies)
		{
			if (Entry.EnemyClass)
			{
				const FBalanceEnemy Enemy = BalanceEnemies::Resolve(Entry.EnemyClass, Level);
				for (int32 Index = 0; Index < Entry.Count; ++Index)
				{
					Enemies.Add(Enemy);
				}
			}
		}
		return Enemies;
	}
}

TArray<TArray<FBalanceEnemy>> BalanceEncounters::ResolveWaves(const FBalanceEncounter& Encounter)
{
	TArray<TArray<FBalanceEnemy>> Waves;
	for (const FEnemyWave& Wave : Encounter.Waves)
	{
		Waves.Add(BalanceEncounterPrivate::ResolveWave(Wave, Encounter.Level));
	}
	return Waves;
}

FBalanceEncounterResult BalanceEncounters::Run(const FBalanceEncounter& Encounter, const FBalanceSetupStats& Setup,
	const FBalanceEncounterParams& Params)
{
	return Run(ResolveWaves(Encounter), Encounter.WaveDelay, Setup, Params);
}

FBalanceEncounterResult BalanceEncounters::Run(const TConstArrayView<TArray<FBalanceEnemy>> Waves, const float WaveDelay,
	const FBalanceSetupStats& Setup, const FBalanceEncounterParams& Params)
{
	using namespace BalanceEncounterPrivate;
	const UBalanceLabSettings& Settings = UBalanceLabSettings::Get();
	const int32 NumFights = Settings.NumFights;
	FRandomStream Random(Settings.Seed);
	FBalanceEncounterResult Result;
	TArray<float> Damages;
	double DamageSum = 0.0;
	double PaidSum = 0.0;
	double TimeSum = 0.0;
	for (int32 Index = 0; Index < NumFights; ++Index)
	{
		FBalanceFight Fight(Setup, Params, Random);
		bool bCleared = true;
		float ClearTime = 0.f;
		for (int32 Wave = 0; Wave < Waves.Num() && bCleared; ++Wave)
		{
			bCleared = Fight.FightWave(Waves[Wave]);
			ClearTime = Fight.GetTime();
			Fight.Rest(WaveDelay);
		}
		const float Damage = Fight.GetDamage();
		Damages.Add(Damage);
		DamageSum += Damage;
		PaidSum += Fight.GetHealthPaid();
		TimeSum += ClearTime;
		Result.ClearedShare += bCleared ? 1.f : 0.f;
		Result.WinShare += bCleared && Damage < Params.PlayerHealth - KINDA_SMALL_NUMBER ? 1.f : 0.f;
	}
	Result.Damage = static_cast<float>(DamageSum / NumFights);
	Result.HealthPaid = static_cast<float>(PaidSum / NumFights);
	Result.ClearTime = static_cast<float>(TimeSum / NumFights);
	Result.ClearedShare /= NumFights;
	Result.WinShare /= NumFights;
	Damages.Sort();
	Result.DamageWorstTail = Damages[FMath::Min(UBalanceLabSettings::GetIndexAt(NumFights, 1.f - Settings.TailShare) + 1, NumFights - 1)];
	return Result;
}
