// Tie parasites that come on a worker (TieParasite R9, R9a, R9b): one entry of a wave, the summoner's minions, and the workers leave. With the
// real blueprints, rules only.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyRitualAbility.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "EngineUtils.h"
#include "Enemies/EnemyMaterializationComponent.h"
#include "Materialization/MaterializationSettings.h"
#include "OfficeWorkers/LaidOffSign.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TieParasiteTestFixture.h"

namespace TieParasiteWaveTest
{
	UClass* InfectedClass() { return EnemyTypesTestContent::LoadTypeClass(TEXT("InfectedWorker")); }

	template <class T>
	TArray<T*> All(const UWorld& World)
	{
		TArray<T*> Found;
		for (TActorIterator<T> It(&World); It; ++It)
		{
			Found.Add(*It);
		}
		return Found;
	}

	bool IsStunned(const AEnemyTieParasite& Parasite)
	{
		return Parasite.GetAbilitySystemComponent()->HasMatchingGameplayTag(EnemyTags::State_Staggered);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteWaveEntryTest, "TypicalShooter.TieParasite.Wave.ComesOnAWorker", ShootingTest::Flags)
bool FTieParasiteWaveEntryTest::RunTest(const FString& Parameters)
{
	using namespace TieParasiteWaveTest;
	if (!TestNotNull(TEXT("BP_Enemy_InfectedWorker"), InfectedClass()))
	{
		return false;
	}
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyWaveSpawner* Spawner = F.World->SpawnActorDeferred<AEnemyWaveSpawner>(AEnemyWaveSpawner::StaticClass(), FTransform());
	FEnemyWave Wave;
	Wave.Enemies.Add({InfectedClass(), 2});
	Spawner->Waves = {Wave};
	Spawner->FirstWaveDelay = 0.1f;
	Spawner->bLoopWaves = false;
	Spawner->SpawnRadius = 300.f;
	Spawner->FinishSpawning(FTransform());
	F.Tick(0.3f);
	const TArray<AEnemyTieParasite*> Parasites = All<AEnemyTieParasite>(*F.World);
	TestEqual(TEXT("As many parasites as the wave says"), Parasites.Num(), 2);
	TestEqual(TEXT("Each with a worker"), All<AOfficeWorker>(*F.World).Num(), 2);
	TestEqual(TEXT("The wave counts the parasites only"), Spawner->GetAliveCount(), 2);
	for (AEnemyTieParasite* Parasite : Parasites)
	{
		TestTrue(TEXT("Sits on a worker, aggressive at once"), Parasite->GetHost() && Parasite->GetHostStage() == ETieHostStage::Aggressive);
		TestTrue(TEXT("The worker stands on the floor"), Parasite->GetHost()
			&& FMath::Abs(Parasite->GetHost()->GetActorLocation().Z - Parasite->GetHost()->GetSimpleCollisionHalfHeight()) < 15.0);
	}
	const float PassTime = GetDefault<UMaterializationSettings>()->GetPassTime();
	AEnemyTieParasite* First = Parasites[0];
	TestTrue(TEXT("The worker appears in the circle, the parasite has none of its own"), First->GetHost()->GetMaterialization()->GetPass() == EMaterializationPass::Appear
		&& First->GetMaterialization()->GetPass() == EMaterializationPass::None && First->GetMaterialization()->IsHeld());
	EnemiesTest::Hit(First->GetHost(), 100000.f);
	EnemiesTest::Hit(First, 100000.f);
	TestTrue(TEXT("Until the circle is at the top nothing reaches them"), First->GetHost() && !First->IsDead());
	F.Tick(PassTime);
	TestFalse(TEXT("Then it fights"), First->GetMaterialization()->IsHeld());
	EnemiesTest::Hit(First, 100000.f);
	F.Tick(0.2f);
	TestTrue(TEXT("Dead on a neck it falls off, the worker lives"), !Parasites[0]->GetHost() && All<AOfficeWorker>(*F.World).Num() == 2);
	TestFalse(TEXT("The fight goes on"), Spawner->IsCleared());
	EnemiesTest::Hit(Parasites[1], 100000.f);
	F.Tick(0.2f);
	TestTrue(TEXT("The parasites dead: cleared, nobody waits for the workers"), Spawner->IsCleared());
	TestEqual(TEXT("A sign in place of each"), All<ALaidOffSign>(*F.World).Num(), 2);
	for (const AOfficeWorker* Worker : All<AOfficeWorker>(*F.World))
	{
		TestEqual(TEXT("The workers vanish in the circle"), Worker->GetMaterialization()->GetPass(), EMaterializationPass::Vanish);
	}
	F.Tick(PassTime);
	TestEqual(TEXT("The workers are gone"), All<AOfficeWorker>(*F.World).Num(), 0);
	F.Tick(10.f);
	TestEqual(TEXT("The signs go out"), All<ALaidOffSign>(*F.World).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteComesAboveFloorTest, "TypicalShooter.TieParasite.Wave.WorkerIsPutOnTheFloor", ShootingTest::Flags)
bool FTieParasiteComesAboveFloorTest::RunTest(const FString& Parameters)
{
	using namespace TieParasiteWaveTest;
	if (!TestNotNull(TEXT("BP_Enemy_InfectedWorker"), InfectedClass()))
	{
		return false;
	}
	TieParasiteTest::FScene S;
	const AEnemyTieParasite* High = S.Spawn<AEnemyTieParasite>(InfectedClass(), FVector(0.0, 2000.0, 110.0));
	const AOfficeWorker* Worker = High->GetHost();
	if (!TestNotNull(TEXT("Comes on a worker"), Worker))
	{
		return false;
	}
	const double Feet = Worker->GetActorLocation().Z - Worker->GetSimpleCollisionHalfHeight();
	TestTrue(FString::Printf(TEXT("Called above the floor, the worker stands on it (%.0f cm)"), Feet), FMath::Abs(Feet) < 5.0);
	S.SpawnPlayer(FVector(1500.0, 2000.0, 0.0));
	TestTrue(TEXT("And walks to the player"), S.Until([Worker] { return Worker->GetActorLocation().X > 100.0; }, 15.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteSummonedLeavesTest, "TypicalShooter.TieParasite.Wave.SummonedWorkerLeaves", ShootingTest::Flags)
bool FTieParasiteSummonedLeavesTest::RunTest(const FString& Parameters)
{
	using namespace TieParasiteWaveTest;
	if (!TestNotNull(TEXT("BP_Enemy_InfectedWorker"), InfectedClass()))
	{
		return false;
	}
	const TieParasiteTest::FScene S(InfectedClass());
	TestTrue(TEXT("Comes on a worker"), S.Parasite->GetHost() != nullptr);
	S.Parasite->ArriveSummoned();
	S.F.Tick(0.5f * S.Parasite->SummonedTime);
	TestTrue(TEXT("Still there half the time later"), S.Parasite->GetHost() != nullptr);
	S.F.Tick(0.5f * S.Parasite->SummonedTime + 0.1f);
	TestEqual(TEXT("Then a sign lights up"), All<ALaidOffSign>(*S.F.World).Num(), 1);
	TestTrue(TEXT("The parasite is thrown down stunned"), !S.Parasite->IsDead() && !S.Parasite->GetHost() && IsStunned(*S.Parasite));
	TestFalse(TEXT("Seen: it does not go with the worker"), S.Parasite->IsHidden() || !S.Parasite->GetMesh()->IsVisible());
	S.F.Tick(GetDefault<UMaterializationSettings>()->GetPassTime());
	TestEqual(TEXT("The worker is gone"), All<AOfficeWorker>(*S.F.World).Num(), 0);
	TestTrue(TEXT("The parasite is still there"), !S.Parasite->IsDead() && !S.Parasite->IsHidden() && S.Parasite->GetMesh()->IsVisible());
	const AOfficeWorker* Next = S.SpawnWorker(S.Parasite->GetActorLocation() * FVector(1.0, 1.0, 0.0) + FVector(600.0, 0.0, 0.0));
	TestTrue(TEXT("Then it finds another"), S.Until([&S, Next] { return S.Parasite->GetHost() == Next; }, 20.f));
	S.F.Tick(1.5f * S.Parasite->SummonedTime);
	TestTrue(TEXT("Who came by themselves stays"), IsValid(Next));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteSummonerTest, "TypicalShooter.Enemies.Types.Summoner.CallsTheInfected", ShootingTest::Flags)
bool FTieParasiteSummonerTest::RunTest(const FString& Parameters)
{
	UClass* Class = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Summoner);
	if (!TestNotNull(TEXT("BP_Enemy_Summoner"), Class))
	{
		return false;
	}
	for (const TSubclassOf<UEnemyAbility>& Ability : Class->GetDefaultObject<AEnemyCharacter>()->GetAbilities()->Abilities)
	{
		if (const UEnemyRitualAbility* Ritual = Cast<UEnemyRitualAbility>(Ability.GetDefaultObject()))
		{
			const AEnemyTieParasite* Minion = Cast<AEnemyTieParasite>(Ritual->MinionClass.GetDefaultObject());
			TestTrue(TEXT("The summoner calls infected workers only"), Minion && Minion->HostClass);
			return true;
		}
	}
	AddError(TEXT("The summoner has no ritual"));
	return false;
}

#endif
