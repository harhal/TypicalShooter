// Rolls a fight's waves from an encounter (Run R11, R13, BiomeSettings R6a). Pure: all randomness from the stream.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/EnemyWaveSpawner.h"

class ULevelEncounter;

namespace LevelArenaWaves
{
	/**
	 * MinWaves-MaxWaves waves; each buys enemies available at Level (MinLevel <= Level, a class, positive weight) by
	 * weight while their cost fits the remaining budget (WaveBudget at Level) and the wave is below MaxEnemiesPerWave.
	 * A wave that could buy nothing gets the cheapest available enemy. No enemy available = no waves.
	 * Then the encounter's companions available at Level join every wave; they cost nothing and roll nothing.
	 */
	TYPICALSHOOTER_API TArray<FEnemyWave> Roll(const ULevelEncounter& Encounter, int32 Level, FRandomStream& Stream);
}
