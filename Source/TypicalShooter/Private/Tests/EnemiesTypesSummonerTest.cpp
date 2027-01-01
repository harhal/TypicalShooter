// Tests for the summoner (enemy tactics R18): its ability is a ritual it stands still for (a telegraph and a circle on
// the floor); completed, SummonCount minions appear around it at its level, never more than MaxMinions alive; a stop or a
// stagger breaks the ritual; minions outlive the summoner; a wave (and so an arena) waits for the minions too.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyRitualAbility.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemyHazardZone.h"
#include "Enemies/Types/EnemySummoner.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "GameFramework/Character.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTypesSummonerTest
{
	struct FScene
	{
		AEnemySummoner* Summoner = nullptr;
		ACharacter* Target = nullptr;
		mutable TArray<AEnemyCharacter*> Summoned;

		explicit FScene(const ShootingTest::FWorldFixture& F, AEnemySummoner* Existing = nullptr)
		{
			EnemiesTest::SpawnFloor(F);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (Existing)
			{
				Summoner = Existing;
			}
			else
			{
				const FTransform Transform(FVector(0.f, 0.f, 100.f));
				Summoner = F.World->SpawnActorDeferred<AEnemySummoner>(ATestEnemySummoner::StaticClass(), Transform, nullptr, nullptr,
					ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				Summoner->SetEnemyLevel(7);
				Summoner->FinishSpawning(Transform);
			}
			Target = F.World->SpawnActor<ACharacter>(FVector(1500.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
			Summoner->GetSummonedDelegate().AddLambda([this](AEnemyCharacter*, AEnemyCharacter* Minion) { Summoned.Add(Minion); });
			F.Tick(0.3f);
		}

		UEnemyRitualAbility& Ability() const
		{
			return *TestEnemies::Ability<UEnemyRitualAbility>(*Summoner, EnemyTags::Ability_Ritual);
		}

		bool Start() const
		{
			return Summoner->GetAbilities()->Use(EnemyTags::Ability_Ritual, Target);
		}

		void Ritual(const ShootingTest::FWorldFixture& F) const
		{
			Start();
			F.Tick(Ability().RitualTime + 0.1f);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerDefaultsTest, "TypicalShooter.Enemies.Types.Summoner.Defaults", ShootingTest::Flags)
bool FEnemiesTypesSummonerDefaultsTest::RunTest(const FString& Parameters)
{
	const AEnemySummoner* Summoner = GetDefault<ATestEnemySummoner>();
	TestTrue(TEXT("No gun"), Summoner->AttackAbility == nullptr);
	TestTrue(TEXT("Far behind: the cover role only"), Summoner->AllowedRoles.Num() == 1 && Summoner->AllowedRoles[0] == EEnemyRole::Cover);
	TestTrue(TEXT("Prefers cover"), Summoner->CoverUse.Cover == EEnemyCoverUse::Always);
	TestNotNull(TEXT("A telegraph"), Summoner->GetTelegraph());
	int32 Cores = 0;
	for (const UEnemyWeakSpotComponent* Spot : TInlineComponentArray<UEnemyWeakSpotComponent*>(Summoner))
	{
		Cores += Spot->Kind == EEnemyWeakSpotKind::Core ? 1 : 0;
	}
	TestEqual(TEXT("Only a head, no core"), Cores, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerRitualTest, "TypicalShooter.Enemies.Types.Summoner.RitualSummons", ShootingTest::Flags)
bool FEnemiesTypesSummonerRitualTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesSummonerTest::FScene S(F);
	TestTrue(TEXT("A ritual"), S.Start() && S.Summoner->IsInRitual());
	TestTrue(TEXT("Telegraphed"), S.Summoner->GetTelegraph()->GetKind() == EEnemyTelegraphKind::Ritual);
	const TWeakObjectPtr<const AEnemyHazardZone> Circle = S.Ability().GetCircle();
	TestTrue(TEXT("A circle on the floor"), Circle.IsValid() && FVector::Dist2D(Circle->GetActorLocation(), S.Summoner->GetActorLocation()) < 5.f);
	TestTrue(TEXT("Stands still"), S.Summoner->IsAttackLocked());
	F.Tick(S.Ability().RitualTime * 0.8f);
	TestEqual(TEXT("Nobody yet"), S.Summoned.Num(), 0);
	F.Tick(S.Ability().RitualTime * 0.2f + 0.1f);
	TestEqual(TEXT("Two minions"), S.Summoned.Num(), 2);
	TestEqual(TEXT("Counted alive"), S.Ability().GetAliveMinions(), 2);
	for (const AEnemyCharacter* Minion : S.Summoned)
	{
		TestTrue(TEXT("A cyber dog"), Minion && Minion->IsA<AEnemyCyberDog>());
		TestTrue(TEXT("Next to it"), Minion && FVector::Dist2D(Minion->GetActorLocation(), S.Summoner->GetActorLocation()) <= S.Ability().SummonRadius + 100.f);
		TestTrue(TEXT("At its level"), Minion && Minion->GetEnemyLevel() == 7);
		TestTrue(TEXT("In the group"), Minion && F.World->GetSubsystem<UEnemyDirectorSubsystem>()->GetEnemies().Contains(Minion));
	}
	TestFalse(TEXT("Ritual over"), S.Summoner->IsInRitual());
	TestFalse(TEXT("The circle is gone"), Circle.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerLimitTest, "TypicalShooter.Enemies.Types.Summoner.Limit", ShootingTest::Flags)
bool FEnemiesTypesSummonerLimitTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesSummonerTest::FScene S(F);
	S.Ritual(F);
	F.Tick(S.Ability().Cooldown);
	S.Ritual(F);
	TestEqual(TEXT("Four minions"), S.Ability().GetAliveMinions(), 4);
	TestFalse(TEXT("At the limit: no attack"), S.Summoner->CanAttack(S.Target));
	F.Tick(S.Ability().Cooldown);
	S.Start();
	TestFalse(TEXT("No ritual at the limit"), S.Summoner->IsInRitual());
	EnemiesTest::Hit(S.Summoned[0], 10000.f);
	F.Tick(0.1f);
	TestEqual(TEXT("A dead one frees a place"), S.Ability().GetAliveMinions(), 3);
	TestTrue(TEXT("May summon again"), S.Summoner->CanAttack(S.Target));
	S.Ritual(F);
	TestEqual(TEXT("Only up to the limit"), S.Ability().GetAliveMinions(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerBreakTest, "TypicalShooter.Enemies.Types.Summoner.Breaks", ShootingTest::Flags)
bool FEnemiesTypesSummonerBreakTest::RunTest(const FString& Parameters)
{
	{
		const ShootingTest::FWorldFixture F(true);
		const EnemiesTypesSummonerTest::FScene S(F);
		S.Start();
		F.Tick(S.Ability().RitualTime * 0.5f);
		S.Summoner->StopAttack();
		TestFalse(TEXT("Stopped"), S.Summoner->IsInRitual());
		TestFalse(TEXT("No sign"), S.Summoner->GetTelegraph()->IsTelegraphing());
		F.Tick(S.Ability().RitualTime);
		TestEqual(TEXT("Nobody summoned"), S.Summoned.Num(), 0);
	}
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesSummonerTest::FScene S(F);
	S.Start();
	F.Tick(S.Ability().RitualTime * 0.5f);
	EnemiesTest::Hit(S.Summoner, S.Summoner->GetHealth()->GetMaxHealth() * 0.3f); // heavy damage: staggered
	TestTrue(TEXT("Staggered"), S.Summoner->IsStaggered());
	TestFalse(TEXT("The stagger breaks the ritual"), S.Summoner->IsInRitual());
	F.Tick(S.Ability().RitualTime);
	TestEqual(TEXT("Nobody summoned"), S.Summoned.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerOutliveTest, "TypicalShooter.Enemies.Types.Summoner.MinionsOutliveIt", ShootingTest::Flags)
bool FEnemiesTypesSummonerOutliveTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesSummonerTest::FScene S(F);
	S.Ritual(F);
	EnemiesTest::Hit(S.Summoner, 10000.f);
	F.Tick(0.5f);
	for (const AEnemyCharacter* Minion : S.Summoned)
	{
		TestTrue(TEXT("The minion lives on"), IsValid(Minion) && !Minion->IsDead());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerWaveTest, "TypicalShooter.Enemies.Types.Summoner.WaveWaitsForMinions", ShootingTest::Flags)
bool FEnemiesTypesSummonerWaveTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyWaveSpawner* Spawner = F.World->SpawnActorDeferred<AEnemyWaveSpawner>(AEnemyWaveSpawner::StaticClass(), FTransform());
	FEnemyWave Wave;
	Wave.Enemies.Add({ATestEnemySummoner::StaticClass(), 1});
	Spawner->Waves = {Wave};
	Spawner->FirstWaveDelay = 0.1f;
	Spawner->bLoopWaves = false;
	Spawner->SpawnRadius = 0.f;
	Spawner->FinishSpawning(FTransform());
	F.Tick(0.3f);
	TArray<AEnemyCharacter*> Enemies = F.World->GetSubsystem<UEnemyDirectorSubsystem>()->GetEnemies();
	AEnemySummoner* Summoner = Enemies.Num() == 1 ? Cast<AEnemySummoner>(Enemies[0]) : nullptr;
	if (!TestNotNull(TEXT("The wave's summoner"), Summoner))
	{
		return false;
	}
	const EnemiesTypesSummonerTest::FScene S(F, Summoner);
	EnemiesTest::WaitUntilAppeared(F);
	S.Ritual(F);
	TestEqual(TEXT("The wave counts the minions"), Spawner->GetAliveCount(), 3);
	EnemiesTest::Hit(Summoner, 10000.f);
	F.Tick(0.2f);
	TestFalse(TEXT("The summoner dead, the wave goes on"), Spawner->IsCleared());
	EnemiesTest::WaitUntilAppeared(F);
	for (AEnemyCharacter* Minion : S.Summoned)
	{
		EnemiesTest::Hit(Minion, 10000.f);
	}
	F.Tick(0.2f);
	TestTrue(TEXT("Its minions dead too: cleared"), Spawner->IsCleared());
	return true;
}

#endif
