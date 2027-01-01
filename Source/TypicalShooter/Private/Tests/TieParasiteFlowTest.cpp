// The real parasite, BP_Enemy_TieParasite with its tree and abilities (TieParasite R1, R4-R6): it gets on a worker and has them walk to
// the player, its sting can be dodged; without workers it attacks itself. Rules only, no numbers of the assets.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Types/TieStingComponent.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TieParasiteTestFixture.h"

namespace TieParasiteFlowTest
{
	UClass* ParasiteClass() { return EnemyTypesTestContent::LoadTypeClass(TEXT("TieParasite")); }

	/** It sits on a worker in front of the player and has just raised its sting at them; false: it did not get there. */
	bool GetsToStrike(const TieParasiteTest::FScene& S)
	{
		return S.Until([&S] { return S.Parasite->GetSting()->GetStep() == ETieStingStep::Raised; }, 20.f);
	}

	bool IsStrikeOver(const TieParasiteTest::FScene& S)
	{
		return S.Until([&S] { return S.Parasite->GetSting()->GetStep() == ETieStingStep::Out; }, 3.f)
			&& S.Until([&S] { return S.Parasite->GetSting()->GetStep() == ETieStingStep::Rest; }, 3.f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteTakesWorkerTest, "TypicalShooter.TieParasite.Blueprint.TakesAWorkerToThePlayer", ShootingTest::Flags)
bool FTieParasiteTakesWorkerTest::RunTest(const FString& Parameters)
{
	UClass* Class = TieParasiteFlowTest::ParasiteClass();
	if (!TestNotNull(TEXT("BP_Enemy_TieParasite"), Class))
	{
		return false;
	}
	TieParasiteTest::FScene S(Class);
	TestTrue(TEXT("Nobody here: wanders"), S.Until([&S] { return S.InState(TEXT("Wander")); }, 1.f));
	const AOfficeWorker* Worker = S.SpawnWorker(FVector(800.0, 0.0, 0.0));
	S.SpawnPlayer(FVector(800.0, 1500.0, 0.0));
	TestTrue(TEXT("Runs to the worker"), S.Until([&S] { return S.InState(TEXT("Approach")); }, 1.f));
	TestTrue(TEXT("Jumps"), S.Until([&S] { return S.InState(TEXT("Leap")); }, 10.f));
	TestTrue(TEXT("Sits on them"), S.Until([&S, Worker] { return S.Parasite->GetHost() == Worker; }, 3.f));
	TestTrue(TEXT("Rides"), S.Until([&S] { return S.InState(TEXT("Ride")); }, 1.f));
	const double Away = FVector::Dist2D(Worker->GetActorLocation(), S.Player->GetActorLocation());
	TestTrue(TEXT("Does not sting before the worker is aggressive"), S.Until([&S] { return S.Parasite->GetHostStage() == ETieHostStage::Aggressive
		|| S.InState(TEXT("Sting")); }, 20.f) && !S.InState(TEXT("Sting")));
	TestTrue(TEXT("The worker walks to the player"), S.Until([&] {
		return FVector::Dist2D(Worker->GetActorLocation(), S.Player->GetActorLocation()) < Away - 200.0; }, 10.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteStingDodgedTest, "TypicalShooter.TieParasite.Host.StingCanBeDodged", ShootingTest::Flags)
bool FTieParasiteStingDodgedTest::RunTest(const FString& Parameters)
{
	UClass* Class = TieParasiteFlowTest::ParasiteClass();
	if (!TestNotNull(TEXT("BP_Enemy_TieParasite"), Class))
	{
		return false;
	}
	TieParasiteTest::FScene S(Class);
	AOfficeWorker* Worker = S.SpawnWorker(FVector(300.0, 0.0, 0.0));
	S.SpawnPlayer(FVector(700.0, 0.0, 0.0));
	TestTrue(TEXT("Sits down"), S.Parasite->ClimbOn(*Worker));
	TestTrue(TEXT("Raises its sting from metres away"), TieParasiteFlowTest::GetsToStrike(S)
		&& FVector::Dist2D(Worker->GetActorLocation(), S.Player->GetActorLocation()) > 200.0);
	TestTrue(TEXT("Strikes"), TieParasiteFlowTest::IsStrikeOver(S));
	const float Hurt = S.PlayerHealth->GetHealth();
	TestTrue(TEXT("Who stands is hit"), Hurt < 1000.f);
	TestFalse(TEXT("Then a pause to answer"), S.Until([&S] { return S.Parasite->GetSting()->GetStep() != ETieStingStep::Rest; }, 1.f));
	TestTrue(TEXT("Strikes again"), TieParasiteFlowTest::GetsToStrike(S));
	TestTrue(TEXT("The blow comes"), S.Until([&S] { return S.Parasite->GetSting()->GetStep() == ETieStingStep::Out; }, 3.f));
	S.Player->SetActorLocation(S.Player->GetActorLocation() + FVector(0.0, 200.0, 0.0));
	TestTrue(TEXT("It ends"), S.Until([&S] { return S.Parasite->GetSting()->GetStep() == ETieStingStep::Rest; }, 3.f));
	TestEqual(TEXT("Who stepped aside is not"), S.PlayerHealth->GetHealth(), Hurt);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteAloneTest, "TypicalShooter.TieParasite.Blueprint.AttacksWithoutWorkers", ShootingTest::Flags)
bool FTieParasiteAloneTest::RunTest(const FString& Parameters)
{
	UClass* Class = TieParasiteFlowTest::ParasiteClass();
	if (!TestNotNull(TEXT("BP_Enemy_TieParasite"), Class))
	{
		return false;
	}
	TieParasiteTest::FScene S(Class);
	S.SpawnPlayer(FVector(900.0, 0.0, 0.0));
	TestTrue(TEXT("Runs to the player"), S.Until([&S] { return S.InState(TEXT("Approach")); }, 1.f));
	TestTrue(TEXT("Stings them"), S.Until([&S] { return S.PlayerHealth->GetHealth() < 1000.f; }, 15.f));
	TestNull(TEXT("A player is no host"), S.Parasite->GetHost());
	UHealthComponent* Health = S.Parasite->GetHealth();
	EnemiesTest::Hit(S.Parasite, 0.6f * Health->GetMaxHealth());
	TestTrue(TEXT("A strong hit staggers it"), S.Until([&S] { return S.InState(TEXT("Staggered")); }, 0.5f));
	return true;
}

#endif
