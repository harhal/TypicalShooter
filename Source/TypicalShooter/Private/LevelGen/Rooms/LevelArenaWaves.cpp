#include "LevelGen/Rooms/LevelArenaWaves.h"

#include "Enemies/EnemyCharacter.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "Random/WeightedRandom.h"

namespace LevelArenaWavesPrivate
{
	float CostOf(const FLevelEncounterEnemy& Enemy)
	{
		return FMath::Max(ULevelGenSettings::Get().MinEnemyCost, Enemy.Cost);
	}

	TArray<const FLevelEncounterEnemy*> Available(const ULevelEncounter& Encounter, const int32 Level)
	{
		TArray<const FLevelEncounterEnemy*> Result;
		for (const FLevelEncounterEnemy& Enemy : Encounter.Enemies)
		{
			if (Enemy.EnemyClass && Enemy.Weight > 0.f && Enemy.MinLevel <= Level)
			{
				Result.Add(&Enemy);
			}
		}
		return Result;
	}

	const FLevelEncounterEnemy* Cheapest(const TArray<const FLevelEncounterEnemy*>& Pool)
	{
		const FLevelEncounterEnemy* Result = Pool[0];
		for (const FLevelEncounterEnemy* Enemy : Pool)
		{
			Result = CostOf(*Enemy) < CostOf(*Result) ? Enemy : Result;
		}
		return Result;
	}

	/** A weighted pick among the enemies whose cost fits Budget; nullptr if none fits. */
	const FLevelEncounterEnemy* PickAffordable(const TArray<const FLevelEncounterEnemy*>& Pool, const float Budget, FRandomStream& Stream)
	{
		TArray<const FLevelEncounterEnemy*> Affordable;
		TArray<float> Weights;
		for (const FLevelEncounterEnemy* Enemy : Pool)
		{
			if (CostOf(*Enemy) <= Budget + KINDA_SMALL_NUMBER)
			{
				Affordable.Add(Enemy);
				Weights.Add(Enemy->Weight);
			}
		}
		const int32 Index = WeightedRandom::PickIndex(Stream, Weights);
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

	FEnemyWave RollWave(const TArray<const FLevelEncounterEnemy*>& Pool, float Budget, const int32 MaxEnemies, FRandomStream& Stream)
	{
		FEnemyWave Wave;
		int32 Count = 0;
		while (Count < MaxEnemies)
		{
			const FLevelEncounterEnemy* Enemy = PickAffordable(Pool, Budget, Stream);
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

	void AddCompanions(FEnemyWave& Wave, const ULevelEncounter& Encounter, const int32 Level)
	{
		for (const FLevelEncounterCompanion& Companion : Encounter.Companions)
		{
			if (Companion.EnemyClass && Companion.MinLevel <= Level)
			{
				Wave.Enemies.Add({Companion.EnemyClass, Companion.Count, Companion.MaxAlive});
			}
		}
	}
}

TArray<FEnemyWave> LevelArenaWaves::Roll(const ULevelEncounter& Encounter, const int32 Level, FRandomStream& Stream)
{
	using namespace LevelArenaWavesPrivate;
	TArray<FEnemyWave> Waves;
	const TArray<const FLevelEncounterEnemy*> Pool = Available(Encounter, Level);
	if (Pool.IsEmpty())
	{
		return Waves;
	}
	const int32 MinWaves = FMath::Max(1, Encounter.MinWaves);
	const int32 WaveCount = Stream.RandRange(MinWaves, FMath::Max(MinWaves, Encounter.MaxWaves));
	const float Budget = Encounter.GetWaveBudget(Level);
	for (int32 Index = 0; Index < WaveCount; ++Index)
	{
		Waves.Add(RollWave(Pool, Budget, FMath::Max(1, Encounter.MaxEnemiesPerWave), Stream));
		AddCompanions(Waves.Last(), Encounter, Level);
	}
	return Waves;
}
