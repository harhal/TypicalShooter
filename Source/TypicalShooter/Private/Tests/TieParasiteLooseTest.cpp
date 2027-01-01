// The rules of the loose tie parasite (TieParasite R1-R3) without its tree: whom it is after, the jump on a neck, the short sting, how it
// is killed.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/Types/TieStingComponent.h"
#include "Tests/PushTestHits.h"
#include "OfficeWorkers/OfficeWorkerKit.h"
#include "Tests/TieParasiteTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteSeeksTest, "TypicalShooter.TieParasite.Loose.SeeksTheNearestWorker", ShootingTest::Flags)
bool FTieParasiteSeeksTest::RunTest(const FString& Parameters)
{
	TieParasiteTest::FScene S;
	S.SpawnPlayer(FVector(-200.0, 0.0, 0.0));
	TestTrue(TEXT("No workers: after the player"), S.Parasite->ChooseTarget() == S.Player);
	S.SpawnWorker(FVector(3000.0, 0.0, 0.0));
	TestTrue(TEXT("A worker far away does not count"), S.Parasite->ChooseTarget() == S.Player);
	AOfficeWorker* Far = S.SpawnWorker(FVector(900.0, 0.0, 0.0));
	AOfficeWorker* Near = S.SpawnWorker(FVector(400.0, 0.0, 0.0));
	TestTrue(TEXT("After the nearest worker, though the player is nearer"), S.Parasite->ChooseTarget() == Near);
	S.Parasite->SkipTarget(*Near);
	TestTrue(TEXT("No way to them: after the next one"), S.Parasite->ChooseTarget() == Far);

	const AEnemyTieParasite* Other = S.Spawn<AEnemyTieParasite>(ATestEnemyTieParasite::StaticClass(), FVector(900.0, 300.0, 30.0));
	TestTrue(TEXT("The other one is after the same worker"), Other->ChooseTarget() == Far);
	S.Parasite->ClimbOn(*Far);
	TestTrue(TEXT("Taken: not any more"), Other->ChooseTarget() == Near);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteLeapsTest, "TypicalShooter.TieParasite.Loose.LeapsOnTheNeck", ShootingTest::Flags)
bool FTieParasiteLeapsTest::RunTest(const FString& Parameters)
{
	const TieParasiteTest::FScene S;
	AOfficeWorker* Worker = S.SpawnWorker(FVector(400.0, 0.0, 0.0));
	S.F.Tick(0.5f); // lands
	TestTrue(TEXT("Leaps"), S.Use(EnemyTags::Ability_HostLeap));
	S.F.Tick(0.3f);
	TestTrue(TEXT("Crouches first, for all to see"), S.Parasite->GetTelegraph()->IsTelegraphing() && !S.Parasite->GetHost());
	TestTrue(TEXT("Sits on the worker"), S.Until([&] { return S.Parasite->GetHost() == Worker; }, 1.5f));
	S.F.Tick(0.1f);
	const FVector Seat = Worker->GetPartMesh(EOfficeWorkerSlot::Body)->GetSocketLocation(Worker->GetKit()->Neck.PortSocket);
	TestTrue(TEXT("At the neck"), S.Parasite->GetActorLocation().Equals(Seat, 1.0));
	TestFalse(TEXT("Nothing to hit there but the worker"), S.Parasite->GetActorEnableCollision());
	TestFalse(TEXT("The crouch is over"), S.Parasite->GetTelegraph()->IsTelegraphing());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteStingsTest, "TypicalShooter.TieParasite.Loose.StingsThePlayer", ShootingTest::Flags)
bool FTieParasiteStingsTest::RunTest(const FString& Parameters)
{
	TieParasiteTest::FScene S;
	S.SpawnPlayer(FVector(120.0, 0.0, 0.0));
	S.F.Tick(0.5f);
	TestTrue(TEXT("Nobody to sit on: stings"), S.Use(EnemyTags::Ability_TieNip));
	S.F.Tick(0.4f);
	TestTrue(TEXT("The sting rises first"), S.Parasite->GetSting()->GetStep() == ETieStingStep::Raised);
	TestEqual(TEXT("No harm yet"), S.PlayerHealth->GetHealth(), 1000.f);
	S.F.Tick(0.5f);
	TestEqual(TEXT("Hurts once"), S.PlayerHealth->GetHealth(), 990.f, 0.01f);
	TestTrue(TEXT("Draws back"), S.Parasite->GetSting()->GetStep() == ETieStingStep::Rest);
	TestNull(TEXT("The player is no host"), S.Parasite->GetAttachParentActor());
	TestFalse(TEXT("A pause after it"), S.Use(EnemyTags::Ability_TieNip));
	S.F.Tick(1.1f);
	S.SpawnWorker(FVector(500.0, 0.0, 0.0));
	TestFalse(TEXT("A worker is near: no time for the player"), S.Parasite->GetAbilities()->Use(EnemyTags::Ability_TieNip, S.Player));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteDiesTest, "TypicalShooter.TieParasite.Loose.StunnedAndKilled", ShootingTest::Flags)
bool FTieParasiteDiesTest::RunTest(const FString& Parameters)
{
	const TieParasiteTest::FScene S;
	S.SpawnWorker(FVector(400.0, 0.0, 0.0));
	S.F.Tick(0.5f);
	S.Use(EnemyTags::Ability_HostLeap);
	PushTest::Stun(*S.Parasite);
	TestTrue(TEXT("Stunned"), S.Parasite->IsStaggered());
	S.F.Tick(1.5f);
	TestNull(TEXT("The jump is broken"), S.Parasite->GetHost());
	EnemiesTest::Hit(S.Parasite, 1000.f);
	TestTrue(TEXT("Killed"), S.Parasite->IsDead());
	return true;
}

#endif
