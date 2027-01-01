// Knocking the tie parasite off a worker's neck (TieParasite R7, R8): by damage, by a push, and the worker lives through everything.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/CharacterMovementComponent.h"
#include "OfficeWorkers/OfficeWorkerDriveComponent.h"
#include "Push/Push.h"
#include "Push/PushableComponent.h"
#include "Tests/TieParasiteTestFixture.h"

namespace TieParasiteKnockOffTest
{
	void Hit(AOfficeWorker& Worker, const float Amount, AActor* By)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
		Damage.Instigator = By;
		IShotDamageReceiver::DealDamage(&Worker, Damage, FHitResult());
	}

	bool IsStunned(const AEnemyTieParasite& Parasite)
	{
		return Parasite.GetAbilitySystemComponent()->HasMatchingGameplayTag(EnemyTags::State_Staggered);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteKnockedOffTest, "TypicalShooter.TieParasite.Host.KnockedOff", ShootingTest::Flags)
bool FTieParasiteKnockedOffTest::RunTest(const FString& Parameters)
{
	using namespace TieParasiteKnockOffTest;
	TieParasiteTest::FScene S;
	AOfficeWorker* Worker = S.SpawnWorker(FVector(400.0, 0.0, 0.0));
	S.SpawnPlayer(FVector(400.0, 1500.0, 0.0));
	const float Health = S.Parasite->GetHealth()->GetHealth();

	S.Parasite->ClimbOn(*Worker);
	Hit(*Worker, 1000.f, S.Parasite);
	TestTrue(TEXT("Enemies do not knock it off"), S.Parasite->GetHost() == Worker);
	Hit(*Worker, 35.f, S.Player);
	TestTrue(TEXT("Holds on through a little damage"), S.Parasite->GetHost() == Worker);
	Hit(*Worker, 35.f, S.Player);
	TestNull(TEXT("Enough of it in all knocks it off"), S.Parasite->GetHost());
	TestTrue(TEXT("Stunned"), IsStunned(*S.Parasite));
	TestEqual(TEXT("Unhurt"), S.Parasite->GetHealth()->GetHealth(), Health);
	TestFalse(TEXT("The worker takes no damage any more"), IShotDamageReceiver::FindOnActor(Worker) != nullptr);
	TestTrue(TEXT("Lies within reach of bullets"), S.Until([&S] { return S.Parasite->GetCharacterMovement()->IsMovingOnGround(); }, 2.f)
		&& S.Parasite->GetActorEnableCollision());
	TestTrue(TEXT("Comes to"), S.Until([&S] { return !IsStunned(*S.Parasite); }, 4.f));
	TestTrue(TEXT("It wants the same worker again"), S.Parasite->ChooseTarget() == Worker);

	S.Parasite->ClimbOn(*Worker);
	Hit(*Worker, 35.f, S.Player);
	TestTrue(TEXT("The damage counts anew"), S.Parasite->GetHost() == Worker);
	FPush Push;
	Push.Direction = FVector::ForwardVector;
	Push.Strength = 10000.f;
	S.F.Tick(10.f);
	Push.ApplyTo(*Worker);
	TestNull(TEXT("A strong push throws it down"), S.Parasite->GetHost());
	TestTrue(TEXT("Stunned as well"), IsStunned(*S.Parasite));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteWorkerSurvivesTest, "TypicalShooter.TieParasite.Host.WorkerSurvives", ShootingTest::Flags)
bool FTieParasiteWorkerSurvivesTest::RunTest(const FString& Parameters)
{
	using namespace TieParasiteKnockOffTest;
	TieParasiteTest::FScene S;
	AOfficeWorker* Worker = S.SpawnWorker(FVector(400.0, 0.0, 0.0));
	S.SpawnPlayer(FVector(400.0, 1500.0, 0.0));
	S.Parasite->ClimbOn(*Worker);
	Hit(*Worker, 100000.f, S.Player);
	S.F.Tick(0.5f);
	TestTrue(TEXT("The worker is still there"), IsValid(Worker) && !Worker->IsActorBeingDestroyed());
	TestFalse(TEXT("Free"), UOfficeWorkerDriveComponent::IsDriven(*Worker) || Worker->IsNeckGlowing());
	TestTrue(TEXT("The parasite too"), IsValid(S.Parasite) && !S.Parasite->IsDead());
	TestTrue(TEXT("The worker can be infected again"), S.Parasite->ClimbOn(*Worker)
		&& S.Parasite->GetHostStage() == ETieHostStage::Tired);
	return true;
}

#endif
