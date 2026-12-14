#include "Enemies/EnemyTypesContent.h"

#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/Rooms/LevelEncounter.h"

namespace EnemyTypesContent
{
	namespace
	{
		struct FPoolEntry
		{
			const TCHAR* Name;
			float Weight;
			float Cost;
			int32 MinLevel;
		};

		/** Corporate security: hackers, buffers, dogs; occult ritual: casters, summoners, dogs; hellfire: drones, dogs, casters. */
		TArray<FPoolEntry> PoolOf(const EArenaStyle Kind)
		{
			switch (Kind)
			{
			case EArenaStyle::Security: return {{Hacker, 1.f, 1.5f, 1}, {Buffer, 0.5f, 2.f, 5}, {CyberDog, 1.f, 1.f, 1}};
			case EArenaStyle::Ritual: return {{Caster, 1.f, 1.5f, 1}, {Summoner, 0.5f, 3.f, 10}, {CyberDog, 1.f, 1.f, 1}};
			default: return {{ImpDrone, 1.5f, 1.f, 1}, {CyberDog, 1.f, 1.f, 1}, {Caster, 0.5f, 1.5f, 5}};
			}
		}

		struct FWaveEntry
		{
			const TCHAR* Name; // nullptr = the shooter
			int32 Count;
		};
	}

	TArray<const TCHAR*> GetTypeNames()
	{
		return {CyberDog, ImpDrone, Caster, Hacker, Buffer, Summoner};
	}

	FString GetClassPath(const TCHAR* Name)
	{
		return FString::Printf(TEXT("%s/BP_Enemy_%s.BP_Enemy_%s_C"), Folder, Name, Name);
	}

	UClass* LoadTypeClass(const TCHAR* Name)
	{
		return LoadClass<AEnemyCharacter>(nullptr, *GetClassPath(Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	void AddTypesToPool(ULevelEncounter& Encounter, const EArenaStyle Kind)
	{
		for (const FPoolEntry& Entry : PoolOf(Kind))
		{
			UClass* Class = LoadTypeClass(Entry.Name);
			if (!Class)
			{
				continue;
			}
			Encounter.Enemies.RemoveAll([Class](const FLevelEncounterEnemy& Enemy) { return Enemy.EnemyClass == Class; });
			FLevelEncounterEnemy& Enemy = Encounter.Enemies.AddDefaulted_GetRef();
			Enemy.EnemyClass = Class;
			Enemy.Weight = Entry.Weight;
			Enemy.Cost = Entry.Cost;
			Enemy.MinLevel = Entry.MinLevel;
		}
	}

	TArray<FEnemyWave> MakeTypeWaves()
	{
		const TArray<TArray<FWaveEntry>> Plan = {
			{{CyberDog, 2}, {nullptr, 2}},
			{{ImpDrone, 2}, {Caster, 1}, {nullptr, 1}},
			{{Hacker, 1}, {Buffer, 1}, {nullptr, 2}},
			{{Summoner, 1}, {nullptr, 2}},
		};
		UClass* Shooter = LoadClass<AEnemyCharacter>(nullptr, ShooterPath);
		TArray<FEnemyWave> Waves;
		for (const TArray<FWaveEntry>& Entries : Plan)
		{
			FEnemyWave Wave;
			for (const FWaveEntry& Entry : Entries)
			{
				UClass* Class = Entry.Name ? LoadTypeClass(Entry.Name) : Shooter;
				if (Class)
				{
					Wave.Enemies.Add({Class, Entry.Count});
				}
			}
			if (!Wave.Enemies.IsEmpty())
			{
				Waves.Add(MoveTemp(Wave));
			}
		}
		return Waves;
	}
}
