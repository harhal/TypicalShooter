#include "LevelGen/Rooms/LevelArenaWaves.h"

#include "Enemies/EnemyCharacter.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "Loot/LootRandom.h"

namespace LevelArenaWavesPrivate
{
	/** Costs below this would let a wave buy enemies forever. */
	constexpr float MinCost = 0.1f;

	float CostOf(const FLevelArenaEnemy& Enemy)
	{
		return FMath::Max(MinCost, Enemy.Cost);
	}

	TArray<const FLevelArenaEnemy*> Available(const ULevelArenaStyle& Style, const int32 Level)
	{
		TArray<const FLevelArenaEnemy*> Result;
		for (const FLevelArenaEnemy& Enemy : Style.Enemies)
		{
			if (Enemy.EnemyClass && Enemy.Weight > 0.f && Enemy.MinLevel <= Level)
			{
				Result.Add(&Enemy);
			}
		}
		return Result;
	}

	const FLevelArenaEnemy* Cheapest(const TArray<const FLevelArenaEnemy*>& Pool)
	{
		const FLevelArenaEnemy* Result = Pool[0];
		for (const FLevelArenaEnemy* Enemy : Pool)
		{
			Result = CostOf(*Enemy) < CostOf(*Result) ? Enemy : Result;
		}
		return Result;
	}

	/** A weighted pick among the enemies whose cost fits Budget; nullptr if none fits. */
	const FLevelArenaEnemy* PickAffordable(const TArray<const FLevelArenaEnemy*>& Pool, const float Budget, FRandomStream& Stream)
	{
		TArray<const FLevelArenaEnemy*> Affordable;
		TArray<float> Weights;
		for (const FLevelArenaEnemy* Enemy : Pool)
		{
			if (CostOf(*Enemy) <= Budget + KINDA_SMALL_NUMBER)
			{
				Affordable.Add(Enemy);
				Weights.Add(Enemy->Weight);
			}
		}
		const int32 Index = LootRandom::PickWeightedIndex(Stream, Weights);
		return Index == INDEX_NONE ? nullptr : Affordable[Index];
	}

	void AddEnemy(FEnemyWave& Wave, const TSubclassOf<AEnemyCharacter> Class)
	{
		if (FEnemyWaveEntry* Entry = Wave.Enemies.FindByPredicate([Class](const FEnemyWaveEntry& E) { return E.EnemyClass == Class; }))
		{
			++Entry->Count;
			return;
		}
		Wave.Enemies.Add({Class, 1});
	}

	FEnemyWave RollWave(const TArray<const FLevelArenaEnemy*>& Pool, float Budget, const int32 MaxEnemies, FRandomStream& Stream)
	{
		FEnemyWave Wave;
		int32 Count = 0;
		while (Count < MaxEnemies)
		{
			const FLevelArenaEnemy* Enemy = PickAffordable(Pool, Budget, Stream);
			if (!Enemy)
			{
				break;
			}
			AddEnemy(Wave, Enemy->EnemyClass);
			Budget -= CostOf(*Enemy);
			++Count;
		}
		if (Count == 0)
		{
			AddEnemy(Wave, Cheapest(Pool)->EnemyClass);
		}
		return Wave;
	}
}

TArray<FEnemyWave> LevelArenaWaves::Roll(const ULevelArenaStyle& Style, const int32 Level, FRandomStream& Stream)
{
	using namespace LevelArenaWavesPrivate;
	TArray<FEnemyWave> Waves;
	const TArray<const FLevelArenaEnemy*> Pool = Available(Style, Level);
	if (Pool.IsEmpty())
	{
		return Waves;
	}
	const int32 MinWaves = FMath::Max(1, Style.MinWaves);
	const int32 WaveCount = Stream.RandRange(MinWaves, FMath::Max(MinWaves, Style.MaxWaves));
	const float Budget = Style.GetWaveBudget(Level);
	for (int32 Index = 0; Index < WaveCount; ++Index)
	{
		Waves.Add(RollWave(Pool, Budget, FMath::Max(1, Style.MaxEnemiesPerWave), Stream));
	}
	return Waves;
}
