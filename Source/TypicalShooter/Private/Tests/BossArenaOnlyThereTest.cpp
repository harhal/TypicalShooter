// Content test of BossArena R16 (encounters are edited by hand): the tiers' bosses are met on the boss arenas only, no common
// fight fields one.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AssetRegistry/AssetRegistryModule.h"
#include "Enemies/EnemyCharacter.h"
#include "Run/RunDefinition.h"
#include "LevelGen/Rooms/LevelEncounter.h"

namespace BossArenaOnlyThereTest
{
	template <typename T>
	TArray<const T*> LoadAll()
	{
		TArray<FAssetData> Found;
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().GetAssetsByClass(T::StaticClass()->GetClassPathName(), Found);
		TArray<const T*> Assets;
		for (const FAssetData& Data : Found)
		{
			if (const T* Asset = Cast<T>(Data.GetAsset()))
			{
				Assets.Add(Asset);
			}
		}
		return Assets;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaOnlyThereTest, "TypicalShooter.BossArena.OnlyThere",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBossArenaOnlyThereTest::RunTest(const FString& Parameters)
{
	TArray<const UClass*> Bosses;
	for (const URunDefinition* Run : BossArenaOnlyThereTest::LoadAll<URunDefinition>())
	{
		for (const FRunLevel& Level : Run->Levels)
		{
			if (const UClass* Boss = Level.BossClass.LoadSynchronous())
			{
				Bosses.AddUnique(Boss);
			}
		}
	}
	const TArray<const ULevelEncounter*> Encounters = BossArenaOnlyThereTest::LoadAll<ULevelEncounter>();
	TestTrue(TEXT("The runs have bosses, the arenas encounters"), !Bosses.IsEmpty() && !Encounters.IsEmpty());
	for (const ULevelEncounter* Encounter : Encounters)
	{
		for (const FLevelEncounterEnemy& Enemy : Encounter->Enemies)
		{
			TestFalse(FString::Printf(TEXT("%s fields a boss (%s)"), *Encounter->GetName(), *GetNameSafe(Enemy.EnemyClass)),
				Bosses.ContainsByPredicate([&Enemy](const UClass* Boss) { return Enemy.EnemyClass && Enemy.EnemyClass->IsChildOf(Boss); }));
		}
	}
	return true;
}

#endif
