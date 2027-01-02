// Who comes through the materialization circle (Docs/Features/Materialization.md R8, R11, R14): the enemies of waves and the minions of
// a summoner; they count at once, and a level that is rebuilt takes them away at once.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/EnemyMaterializationComponent.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "Enemies/Abilities/EnemyRitualAbility.h"
#include "Enemies/Types/EnemyTieParasite.h"
#include "Materialization/MaterializationSettings.h"
#include "OfficeWorkers/OfficeWorker.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesAppearingWavesTest
{
	using EPass = EMaterializationPass;

	AEnemyWaveSpawner* SpawnWave(const ShootingTest::FWorldFixture& F, const int32 Count)
	{
		EnemiesTest::SpawnFloor(F);
		AEnemyWaveSpawner* Spawner = F.World->SpawnActorDeferred<AEnemyWaveSpawner>(AEnemyWaveSpawner::StaticClass(), FTransform::Identity);
		FEnemyWave Wave;
		Wave.Enemies.Add({ATestEnemy::StaticClass(), Count});
		Spawner->Waves = {Wave};
		Spawner->bLoopWaves = false;
		Spawner->SpawnRadius = 400.f;
		Spawner->FinishSpawning(FTransform::Identity);
		return Spawner;
	}

	TArray<AEnemyCharacter*> Enemies(const ShootingTest::FWorldFixture& F)
	{
		return F.World->GetSubsystem<UEnemyDirectorSubsystem>()->GetEnemies();
	}

	/** Who goes through the circle: the enemy itself, or the worker it comes on. */
	const UMaterializationComponent* CircleOf(const AEnemyCharacter& Enemy)
	{
		const AEnemyTieParasite* Parasite = Cast<AEnemyTieParasite>(&Enemy);
		return Parasite && Parasite->GetHost() ? Parasite->GetHost()->FindComponentByClass<UMaterializationComponent>() : Enemy.GetMaterialization();
	}

	bool AllAppear(const TArray<AEnemyCharacter*>& Enemies)
	{
		return !Enemies.ContainsByPredicate([](const AEnemyCharacter* Enemy) 
		{
			const UMaterializationComponent* Circle = CircleOf(*Enemy);
			return !Circle || Circle->GetPass() != EPass::Appear;
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesAppearingWaveTest, "TypicalShooter.Enemies.Appearing.WaveCountsItAtOnce", ShootingTest::Flags)
bool FEnemiesAppearingWaveTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesAppearingWavesTest;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyWaveSpawner* Spawner = SpawnWave(F, 2);
	const TArray<AEnemyCharacter*> Wave = Enemies(F);
	TestEqual(TEXT("Both count while they appear"), Spawner->GetAliveCount(), 2);
	TestTrue(TEXT("They come through the circle"), Wave.Num() == 2 && AllAppear(Wave));
	F.Tick(GetDefault<UMaterializationSettings>()->GetPassTime() + 0.1f);
	TestTrue(TEXT("One vanishes"), Wave[0]->GetMaterialization()->Vanish());
	F.Tick(GetDefault<UMaterializationSettings>()->GetPassTime() + 0.1f);
	TestEqual(TEXT("It left the wave"), Spawner->GetAliveCount(), 1);
	TestFalse(TEXT("The wave goes on"), Spawner->IsCleared());
	Wave[1]->GetMaterialization()->Vanish();
	F.Tick(GetDefault<UMaterializationSettings>()->GetPassTime() + 0.1f);
	TestTrue(TEXT("The wave is over when the last one is gone"), Spawner->IsCleared());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesAppearingRebuildTest, "TypicalShooter.Enemies.Appearing.RebuiltLevelTakesThemAtOnce", ShootingTest::Flags)
bool FEnemiesAppearingRebuildTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesAppearingWavesTest;
	for (const EPass Pass : {EPass::Appear, EPass::Vanish})
	{
		const ShootingTest::FWorldFixture F(true);
		AEnemyWaveSpawner* Spawner = SpawnWave(F, 1);
		const TArray<AEnemyCharacter*> Wave = Enemies(F);
		if (Pass == EPass::Vanish)
		{
			F.Tick(GetDefault<UMaterializationSettings>()->GetPassTime() + 0.1f);
			Wave[0]->GetMaterialization()->Vanish();
		}
		TestTrue(TEXT("In its pass"), Wave[0]->GetMaterialization()->GetPass() == Pass);
		Spawner->Destroy();
		TestTrue(TEXT("It does not stay for the rest of it"), Wave[0]->IsActorBeingDestroyed());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesAppearingMinionsTest, "TypicalShooter.Enemies.Appearing.MinionsComeThroughIt", ShootingTest::Flags)
bool FEnemiesAppearingMinionsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesAppearingWavesTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEnemySummoner* Summoner = F.World->SpawnActor<ATestEnemySummoner>(FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
	AActor* Target = F.World->SpawnActor<ACharacter>(FVector(1500.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
	TArray<AEnemyCharacter*> Minions;
	Summoner->GetSummonedDelegate().AddLambda([&Minions](AEnemyCharacter*, AEnemyCharacter* Minion) { Minions.Add(Minion); });
	F.Tick(0.3f);
	TestTrue(TEXT("Who is just put on a level does not"), Summoner->GetMaterialization()->GetPass() == EPass::None);
	TestTrue(TEXT("A ritual"), Summoner->GetAbilities()->Use(EnemyTags::Ability_Ritual, Target));
	F.Tick(TestEnemies::Ability<UEnemyRitualAbility>(*Summoner, EnemyTags::Ability_Ritual)->RitualTime + 0.1f);
	TestTrue(TEXT("Its minions appear in circles"), !Minions.IsEmpty() && AllAppear(Minions));
	return true;
}

#endif
